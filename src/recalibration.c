#include "vmar_prototypes/recalibration.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "incremental_private.h"


static int product(size_t a,size_t b,size_t *out) {
    if(a && b>SIZE_MAX/a)return 0;
    *out=a*b;return 1;
}
static void *alloc_checked(size_t n,size_t size) {
    size_t bytes;
    if(!product(n,size,&bytes))return NULL;
    return malloc(bytes ? bytes : 1);
}
static size_t position(const vmar_proto_incremental_description *d,uint32_t id) {
    for(size_t k=0;k<d->class_count;++k)if(d->class_ids[k]==id)return k;
    return d->class_count;
}
static int contains(const uint64_t *a,size_t n,uint64_t id) {
    for(size_t i=0;i<n;++i)if(a[i]==id)return 1;
    return 0;
}
static int valid_partition(const vmar_proto_partition_view *p,
                           const vmar_proto_incremental_description *d) {
    return p&&p->struct_size==sizeof(*p)&&p->data.struct_size==sizeof(p->data)&&
        p->data.sample_count&&p->data.features&&p->data.class_ids&&
        p->data.schema_id&&p->origin_ids&&p->data.feature_dim==d->feature_dim&&
        p->data.row_stride>=d->feature_dim&&
        (p->data.sample_count-1)<=(SIZE_MAX-d->feature_dim)/p->data.row_stride;
}
static int cmp_double(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static double quantile7(double *a,size_t n,double p) {
    qsort(a,n,sizeof(double),cmp_double);
    double h=(double)(n-1)*p;
    size_t lo=(size_t)floor(h);
    if(lo>=n-1)return a[n-1];
    double t=h-(double)lo;
    return a[lo]+t*(a[lo+1]-a[lo]);
}
static int close_num(double a,double b) {
    return isfinite(a)&&isfinite(b)&&fabs(a-b)<=1e-12+1e-12*fmax(fabs(a),fabs(b));
}
static vmar_proto_status predict_one(const vmar_proto_incremental_state *s,
   const vmar_proto_incremental_description *d,const double *x,
   double *distance,double *score,double *probs,double *workspace,uint32_t *winner) {
    vmar_proto_matrix_view q={sizeof(q),x,1,d->feature_dim,d->feature_dim,d->schema_id};
    unsigned char tie=0;
    vmar_proto_output_view o={sizeof(o),distance,score,probs,winner,&tie,d->class_count,1};
    return vmar_proto_incremental_predict_batch(s,&q,&o,workspace,3*d->class_count);
}

void vmar_proto_revision_calibration_destroy(vmar_proto_revision_calibration *c) {
    if(!c)return;
    free(c->ids);free(c->counts);free(c->centroids);free(c->radii);free(c);
}

vmar_proto_status vmar_proto_incremental_recalibrate_new(
    const vmar_proto_incremental_state *state,
    const vmar_proto_partition_view *train,
    const vmar_proto_partition_view *cal,
    const vmar_proto_calibration_config *cfg,
    vmar_proto_revision_calibration **out) {
    if(!out)return VMAR_PROTO_ERR_ARGUMENT;
    *out=NULL;
    if(!state||!cfg||cfg->struct_size!=sizeof(*cfg)||
       !isfinite(cfg->score_quantile)||!isfinite(cfg->margin_quantile)||
       !isfinite(cfg->radius_quantile)||cfg->score_quantile<0||
       cfg->score_quantile>1||cfg->margin_quantile<0||
       cfg->margin_quantile>1||cfg->radius_quantile<0||
       cfg->radius_quantile>1||!cfg->min_correct)
        return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_incremental_description d={.struct_size=sizeof(d)};
    vmar_proto_status st=vmar_proto_incremental_describe(state,&d);
    if(st!=VMAR_PROTO_OK)return st;
    if(!valid_partition(train,&d)||!valid_partition(cal,&d))return VMAR_PROTO_ERR_ARGUMENT;
    if(strcmp(train->data.schema_id,d.schema_id)||strcmp(cal->data.schema_id,d.schema_id))
        return VMAR_PROTO_ERR_SCHEMA;
    if(d.class_count<2)return VMAR_PROTO_ERR_STATE;
    if(train->data.sample_count!=d.trained_samples||
       train->data.sample_count!=d.tracked_origin_count)return VMAR_PROTO_ERR_STATE;
    for(size_t i=0;i<train->data.sample_count;++i) {
        if(!train->origin_ids[i]||!contains(state->origins,state->origin_n,train->origin_ids[i])||contains(train->origin_ids,i,train->origin_ids[i]))
            return VMAR_PROTO_ERR_STATE;
        if(contains(cal->origin_ids,cal->data.sample_count,train->origin_ids[i]))
            return VMAR_PROTO_ERR_STATE;
    }
    for(size_t i=0;i<cal->data.sample_count;++i)
        if(!cal->origin_ids[i]||!contains(state->reserved,state->reserved_n,cal->origin_ids[i])||contains(cal->origin_ids,i,cal->origin_ids[i]))
            return VMAR_PROTO_ERR_STATE;
    size_t k=d.class_count,n=train->data.sample_count,nc=cal->data.sample_count,cells,buffer_n;
    if(!product(k,d.feature_dim,&cells)||!product(k,6,&buffer_n)||
       n>SIZE_MAX-buffer_n||nc>(SIZE_MAX-buffer_n-n)/2)
        return VMAR_PROTO_ERR_CAPACITY;
    buffer_n+=n+2*nc;
    double *buf=alloc_checked(buffer_n,sizeof(double));
    size_t *counts=calloc(k,sizeof(size_t));
    double *sum=calloc(cells,sizeof(double));
    vmar_proto_revision_calibration *c=calloc(1,sizeof(*c));
    if(!buf||!counts||!sum||!c){st=VMAR_PROTO_ERR_ALLOC;goto fail;}
    c->ids=alloc_checked(k,sizeof(uint32_t));
    c->counts=alloc_checked(k,sizeof(size_t));
    c->centroids=alloc_checked(cells,sizeof(double));
    c->radii=alloc_checked(k,sizeof(double));
    if(!c->ids||!c->counts||!c->centroids||!c->radii){st=VMAR_PROTO_ERR_ALLOC;goto fail;}
    double *dist=buf,*score=dist+k,*prob=score+k,*work=prob+k;
    double *radius_values=work+3*k,*best_values=radius_values+n,*margin_values=best_values+nc;
    for(size_t i=0;i<n;++i){
        size_t cls=position(&d,train->data.class_ids[i]);
        if(cls==k){st=VMAR_PROTO_ERR_CLASS;goto fail;}
        ++counts[cls];
        for(size_t j=0;j<d.feature_dim;++j){
            size_t t=cls*d.feature_dim+j;
            double v=train->data.features[i*train->data.row_stride+j];
            if(!isfinite(v)){st=VMAR_PROTO_ERR_NUMERIC;goto fail;}
            sum[t]+=v;
            if(!isfinite(sum[t])){st=VMAR_PROTO_ERR_NUMERIC;goto fail;}
        }
    }
    for(size_t cls=0;cls<k;++cls){
        if(counts[cls]!=d.class_counts[cls]){st=VMAR_PROTO_ERR_STATE;goto fail;}
        for(size_t j=0;j<d.feature_dim;++j){
            size_t t=cls*d.feature_dim+j;
            if(!close_num(sum[t]/(double)counts[cls],d.centroids[t])){
                st=VMAR_PROTO_ERR_STATE;goto fail;
            }
        }
        size_t used=0;
        for(size_t i=0;i<n;++i)if(train->data.class_ids[i]==d.class_ids[cls]){
            uint32_t winner=0;
            st=predict_one(state,&d,train->data.features+i*train->data.row_stride,
                           dist,score,prob,work,&winner);
            if(st!=VMAR_PROTO_OK)goto fail;
            radius_values[used++]=dist[cls];
        }
        c->radii[cls]=quantile7(radius_values,used,cfg->radius_quantile);
    }
    size_t correct=0;
    for(size_t i=0;i<nc;++i){
        size_t target=position(&d,cal->data.class_ids[i]);
        if(target==k){st=VMAR_PROTO_ERR_CLASS;goto fail;}
        uint32_t winner=0;
        st=predict_one(state,&d,cal->data.features+i*cal->data.row_stride,
                       dist,score,prob,work,&winner);
        if(st!=VMAR_PROTO_OK)goto fail;
        if(winner!=cal->data.class_ids[i])continue;
        double runner=0;
        for(size_t j=0;j<k;++j)if(j!=target&&prob[j]>runner)runner=prob[j];
        best_values[correct]=prob[target];
        margin_values[correct]=prob[target]-runner;
        ++correct;
    }
    if(correct<cfg->min_correct){st=VMAR_PROTO_ERR_STATE;goto fail;}
    c->score_floor=quantile7(best_values,correct,cfg->score_quantile);
    c->margin_floor=quantile7(margin_values,correct,cfg->margin_quantile);
    c->revision=d.revision;c->k=k;c->d=d.feature_dim;
    c->n_train=n;c->n_cal=nc;c->n_correct=correct;
    c->temperature=d.temperature;c->cautious=cfg->allow_cautious?1:0;
    c->config=*cfg;c->config.allow_cautious=c->cautious;
    c->ledger_identity=vmar_proto_internal_ledger_identity(state);
    memcpy(c->ids,d.class_ids,k*sizeof(uint32_t));
    memcpy(c->counts,d.class_counts,k*sizeof(size_t));
    memcpy(c->centroids,d.centroids,cells*sizeof(double));
    strcpy(c->schema,d.schema_id);
    free(buf);free(counts);free(sum);*out=c;return VMAR_PROTO_OK;
fail:
    free(buf);free(counts);free(sum);vmar_proto_revision_calibration_destroy(c);return st;
}

vmar_proto_status vmar_proto_revision_calibration_describe(
    const vmar_proto_revision_calibration *c,
    vmar_proto_revision_calibration_description *out) {
    if(!c||!out||out->struct_size!=sizeof(*out))return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_revision_calibration_description d={sizeof(d),c->revision,c->n_train,
      c->n_cal,c->n_correct,c->k,c->score_floor,c->margin_floor,c->radii,c->schema};
    *out=d;return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_incremental_decide_calibrated(
    const vmar_proto_incremental_state *state,
    const vmar_proto_revision_calibration *c,
    const vmar_proto_matrix_view *query,
    vmar_proto_decision *out) {
    if(!state||!c||!query||!out||query->struct_size!=sizeof(*query)||
       out->struct_size!=sizeof(*out)||!query->features||!query->schema_id||
       query->sample_count!=1)return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_incremental_description d={.struct_size=sizeof(d)};
    vmar_proto_status st=vmar_proto_incremental_describe(state,&d);
    if(st!=VMAR_PROTO_OK)return st;
    if(query->feature_dim!=d.feature_dim||query->row_stride<d.feature_dim)
        return VMAR_PROTO_ERR_DIMENSION;
    if(strcmp(query->schema_id,d.schema_id))return VMAR_PROTO_ERR_SCHEMA;
    if(c->ledger_identity!=vmar_proto_internal_ledger_identity(state)||c->revision!=d.revision||c->k!=d.class_count||c->d!=d.feature_dim||
       c->temperature!=d.temperature||strcmp(c->schema,d.schema_id))
        return VMAR_PROTO_ERR_STATE;
    for(size_t k=0;k<c->k;++k) {
        if(c->ids[k]!=d.class_ids[k]||c->counts[k]!=d.class_counts[k])
            return VMAR_PROTO_ERR_STATE;
    }
    size_t cells;
    if(!product(c->k,c->d,&cells)||
       memcmp(c->centroids,d.centroids,cells*sizeof(double)))
        return VMAR_PROTO_ERR_STATE;
    size_t k=c->k;
    double *buf=alloc_checked(6*k,sizeof(double));
    if(!buf)return VMAR_PROTO_ERR_ALLOC;
    double *dist=buf,*score=dist+k,*probs=score+k,*work=probs+k;
    uint32_t winner=0;
    st=predict_one(state,&d,query->features,dist,score,probs,work,&winner);
    if(st!=VMAR_PROTO_OK){free(buf);return st;}
    size_t cls=position(&d,winner);
    double runner=0;
    for(size_t j=0;j<k;++j)if(j!=cls&&probs[j]>runner)runner=probs[j];
    vmar_proto_decision r={0};r.struct_size=sizeof(r);
    r.predicted_class_id=winner;r.best_score=probs[cls];
    r.margin=probs[cls]-runner;
    r.winning_distance=dist[cls];r.winning_radius=c->radii[cls];
    if(r.best_score>=c->score_floor && r.margin>=c->margin_floor){
        r.kind=VMAR_PROTO_ACCEPT;r.reason=VMAR_PROTO_REASON_CONFIDENT;
    }else if(c->cautious&&r.winning_distance<=r.winning_radius){
        r.kind=VMAR_PROTO_CAUTIOUS_ACCEPT;
        r.reason=VMAR_PROTO_REASON_GEOMETRIC_CAUTION;
    }else{
        r.kind=VMAR_PROTO_REJECT;r.reason=VMAR_PROTO_REASON_OUTSIDE_POLICY;
    }
    *out=r;free(buf);return VMAR_PROTO_OK;
}
