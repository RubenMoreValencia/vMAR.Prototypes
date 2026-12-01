#include "vmar_prototypes/incremental.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct vmar_proto_incremental_state {
    size_t dim,k,n,origin_n,reserved_n,event_n;
    uint64_t revision;
    uint32_t *ids;
    size_t *counts;
    double *mu;
    uint64_t *origins,*reserved,*events;
    char schema[VMAR_PROTO_SCHEMA_MAX];
    double temperature;
    vmar_proto_incremental_calibration_state calibration_state;
};

static int mul_size(size_t a,size_t b,size_t *out) {
    if(a && b>SIZE_MAX/a)return 0;
    *out=a*b;return 1;
}
static int add_size(size_t a,size_t b,size_t *out) {
    if(b>SIZE_MAX-a)return 0;
    *out=a+b;return 1;
}
static int schema_valid(const char *s) {
    if(!s||!s[0])return 0;
    for(size_t i=1;i<VMAR_PROTO_SCHEMA_MAX;++i)if(s[i]=='\0')return 1;
    return 0;
}
static size_t find_id(const uint32_t *ids,size_t n,uint32_t v) {
    for(size_t i=0;i<n;++i)if(ids[i]==v)return i;
    return n;
}
static int has_origin(const uint64_t *ids,size_t n,uint64_t v) {
    for(size_t i=0;i<n;++i)if(ids[i]==v)return 1;
    return 0;
}
static void *checked_alloc(size_t count,size_t element) {
    size_t bytes;
    if(!mul_size(count,element,&bytes))return NULL;
    return malloc(bytes?bytes:1);
}

void vmar_proto_incremental_destroy(vmar_proto_incremental_state *s) {
    if(!s)return;
    free(s->ids);free(s->counts);free(s->mu);
    free(s->origins);free(s->reserved);free(s->events);free(s);
}

vmar_proto_status vmar_proto_incremental_from_model(
    const vmar_proto_incremental_init *init,
    vmar_proto_incremental_state **out) {
    if(!out)return VMAR_PROTO_ERR_ARGUMENT;
    *out=NULL;
    if(!init||init->struct_size!=sizeof(*init)||!init->base_model||
       !init->train_origin_ids||
       (init->reserved_origin_count&&!init->reserved_origin_ids))
        return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_description d={.struct_size=sizeof(d)};
    vmar_proto_status st=vmar_proto_model_describe(init->base_model,&d);
    if(st!=VMAR_PROTO_OK)return st;
    if(!d.feature_dim||!d.class_count||!d.trained_samples||
       !schema_valid(d.schema_id))return VMAR_PROTO_ERR_STATE;
    size_t cells;
    if(!mul_size(d.class_count,d.feature_dim,&cells))return VMAR_PROTO_ERR_CAPACITY;
    for(size_t i=0;i<d.trained_samples;++i) {
        if(!init->train_origin_ids[i]||
           has_origin(init->train_origin_ids,i,init->train_origin_ids[i])||
           has_origin(init->reserved_origin_ids,init->reserved_origin_count,init->train_origin_ids[i]))
            return VMAR_PROTO_ERR_STATE;
    }
    for(size_t i=0;i<init->reserved_origin_count;++i)
        if(!init->reserved_origin_ids[i]||
           has_origin(init->reserved_origin_ids,i,init->reserved_origin_ids[i]))
            return VMAR_PROTO_ERR_STATE;
    vmar_proto_incremental_state *s=calloc(1,sizeof(*s));
    if(!s)return VMAR_PROTO_ERR_ALLOC;
    s->dim=d.feature_dim;s->k=d.class_count;s->n=d.trained_samples;
    s->origin_n=d.trained_samples;s->reserved_n=init->reserved_origin_count;
    s->temperature=d.temperature;s->revision=0;
    s->calibration_state=VMAR_PROTO_INCREMENTAL_UNCALIBRATED;
    s->ids=checked_alloc(s->k,sizeof(uint32_t));
    s->counts=checked_alloc(s->k,sizeof(size_t));
    s->mu=checked_alloc(cells,sizeof(double));
    s->origins=checked_alloc(s->origin_n,sizeof(uint64_t));
    s->reserved=checked_alloc(s->reserved_n,sizeof(uint64_t));
    if(!s->ids||!s->counts||!s->mu||!s->origins||!s->reserved){
        vmar_proto_incremental_destroy(s);return VMAR_PROTO_ERR_ALLOC;
    }
    memcpy(s->ids,d.class_ids,s->k*sizeof(uint32_t));
    memcpy(s->counts,d.class_counts,s->k*sizeof(size_t));
    memcpy(s->mu,d.centroids,cells*sizeof(double));
    memcpy(s->origins,init->train_origin_ids,s->origin_n*sizeof(uint64_t));
    if(s->reserved_n)memcpy(s->reserved,init->reserved_origin_ids,s->reserved_n*sizeof(uint64_t));
    strcpy(s->schema,d.schema_id);
    *out=s;return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_incremental_update_new(
    const vmar_proto_incremental_state *p,
    const vmar_proto_incremental_batch *b,
    vmar_proto_incremental_state **out,
    vmar_proto_incremental_receipt *receipt) {
    if(!out)return VMAR_PROTO_ERR_ARGUMENT;
    *out=NULL;
    if(!p||!b||!receipt||receipt->struct_size!=sizeof(*receipt)||
       b->struct_size!=sizeof(*b)||b->data.struct_size!=sizeof(b->data)||
       !b->data.sample_count||!b->data.features||!b->data.class_ids||
       !b->origin_ids||!b->event_id||!schema_valid(b->data.schema_id))
        return VMAR_PROTO_ERR_ARGUMENT;
    if(b->data.feature_dim!=p->dim||b->data.row_stride<p->dim)
        return VMAR_PROTO_ERR_DIMENSION;
    if(strcmp(b->data.schema_id,p->schema))return VMAR_PROTO_ERR_SCHEMA;
    if(p->revision==UINT64_MAX ||
       has_origin(p->events,p->event_n,b->event_id))return VMAR_PROTO_ERR_STATE;
    size_t cells, nnew, onew, enew, span;
    if(!mul_size(p->k,p->dim,&cells)||
       !add_size(p->n,b->data.sample_count,&nnew)||
       !add_size(p->origin_n,b->data.sample_count,&onew)||
       !add_size(p->event_n,1,&enew)||
       !mul_size(b->data.sample_count-1,b->data.row_stride,&span)||
       span>SIZE_MAX-p->dim)return VMAR_PROTO_ERR_CAPACITY;
    for(size_t i=0;i<b->data.sample_count;++i){
        uint64_t id=b->origin_ids[i];
        if(!id||has_origin(p->origins,p->origin_n,id)||
           has_origin(p->reserved,p->reserved_n,id)||
           has_origin(b->origin_ids,i,id))return VMAR_PROTO_ERR_STATE;
        if(find_id(p->ids,p->k,b->data.class_ids[i])==p->k)
            return VMAR_PROTO_ERR_CLASS;
        for(size_t j=0;j<p->dim;++j)
            if(!isfinite(b->data.features[i*b->data.row_stride+j]))
                return VMAR_PROTO_ERR_NUMERIC;
    }
    vmar_proto_incremental_state *s=calloc(1,sizeof(*s));
    if(!s)return VMAR_PROTO_ERR_ALLOC;
    s->dim=p->dim;s->k=p->k;s->n=nnew;s->origin_n=onew;
    s->reserved_n=p->reserved_n;s->event_n=enew;
    s->revision=p->revision+1;s->temperature=p->temperature;
    s->calibration_state=VMAR_PROTO_INCREMENTAL_STALE;
    memcpy(s->schema,p->schema,sizeof(s->schema));
    s->ids=checked_alloc(s->k,sizeof(uint32_t));
    s->counts=checked_alloc(s->k,sizeof(size_t));
    s->mu=checked_alloc(cells,sizeof(double));
    s->origins=checked_alloc(onew,sizeof(uint64_t));
    s->reserved=checked_alloc(s->reserved_n,sizeof(uint64_t));
    s->events=checked_alloc(enew,sizeof(uint64_t));
    if(!s->ids||!s->counts||!s->mu||!s->origins||!s->reserved||!s->events){
        vmar_proto_incremental_destroy(s);return VMAR_PROTO_ERR_ALLOC;
    }
    memcpy(s->ids,p->ids,p->k*sizeof(uint32_t));
    memcpy(s->counts,p->counts,p->k*sizeof(size_t));
    memcpy(s->mu,p->mu,cells*sizeof(double));
    memcpy(s->origins,p->origins,p->origin_n*sizeof(uint64_t));
    memcpy(s->origins+p->origin_n,b->origin_ids,b->data.sample_count*sizeof(uint64_t));
    if(s->reserved_n)memcpy(s->reserved,p->reserved,s->reserved_n*sizeof(uint64_t));
    if(p->event_n)memcpy(s->events,p->events,p->event_n*sizeof(uint64_t));
    s->events[p->event_n]=b->event_id;

    /* PT-F1 refit sums in row order; PT-F3 weighted means are mathematically
       equivalent but not promised bit-identical under IEEE 754. */
    double *sums=calloc(cells,sizeof(double));
    size_t *added=calloc(p->k,sizeof(size_t));
    if(!sums||!added){free(sums);free(added);vmar_proto_incremental_destroy(s);return VMAR_PROTO_ERR_ALLOC;}
    vmar_proto_status st=VMAR_PROTO_OK;
    for(size_t i=0;i<b->data.sample_count;++i){
        size_t k=find_id(p->ids,p->k,b->data.class_ids[i]);
        if(added[k]==SIZE_MAX||p->counts[k]>SIZE_MAX-added[k]-1){st=VMAR_PROTO_ERR_CAPACITY;goto fail;}
        ++added[k];
        for(size_t j=0;j<p->dim;++j){
            size_t t=k*p->dim+j;
            sums[t]+=b->data.features[i*b->data.row_stride+j];
            if(!isfinite(sums[t])){st=VMAR_PROTO_ERR_NUMERIC;goto fail;}
        }
    }
    for(size_t k=0;k<p->k;++k){
        if(!added[k])continue;
        s->counts[k]+=added[k];
        for(size_t j=0;j<p->dim;++j){
            size_t t=k*p->dim+j;
            double next=((double)p->counts[k]*p->mu[t]+sums[t])/(double)s->counts[k];
            if(!isfinite(next)){st=VMAR_PROTO_ERR_NUMERIC;goto fail;}
            s->mu[t]=next;
        }
    }
    free(sums);free(added);
    vmar_proto_incremental_receipt r={sizeof(r),b->event_id,p->revision,s->revision,
                                      b->data.sample_count,s->calibration_state};
    *out=s;*receipt=r;return VMAR_PROTO_OK;
fail:
    free(sums);free(added);vmar_proto_incremental_destroy(s);return st;
}

vmar_proto_status vmar_proto_incremental_describe(
    const vmar_proto_incremental_state *s,vmar_proto_incremental_description *out) {
    if(!s||!out||out->struct_size!=sizeof(*out))return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_incremental_description d={sizeof(d),s->dim,s->k,s->n,s->revision,
        s->ids,s->counts,s->mu,s->schema,s->temperature,s->origin_n,s->event_n,
        s->calibration_state};
    *out=d;return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_incremental_predict_batch(
    const vmar_proto_incremental_state *s,const vmar_proto_matrix_view *q,
    vmar_proto_output_view *out,double *work,size_t available) {
    if(!s||!q||!out||q->struct_size!=sizeof(*q)||out->struct_size!=sizeof(*out)||
       !q->features||!q->sample_count||!schema_valid(q->schema_id)||!work||
       !out->distances||!out->scores||!out->normalized_scores||
       !out->predicted_class_ids||!out->tie_flags)return VMAR_PROTO_ERR_ARGUMENT;
    if(q->feature_dim!=s->dim||q->row_stride<s->dim)return VMAR_PROTO_ERR_DIMENSION;
    if(strcmp(q->schema_id,s->schema))return VMAR_PROTO_ERR_SCHEMA;
    size_t cells,need,span;
    if(!mul_size(q->sample_count,s->k,&cells)||!mul_size(cells,3,&need)||
       !mul_size(need,sizeof(double),&span)||
       !mul_size(q->sample_count-1,q->row_stride,&span)||
       span>SIZE_MAX-s->dim)return VMAR_PROTO_ERR_CAPACITY;
    if(available<need||out->matrix_capacity<cells||out->row_capacity<q->sample_count)
        return VMAR_PROTO_ERR_CAPACITY;
    double *dist=work,*scores=work+cells,*norm=work+2*cells;
    for(size_t i=0;i<q->sample_count;++i){
        const double *x=q->features+i*q->row_stride;
        for(size_t j=0;j<s->dim;++j)if(!isfinite(x[j]))return VMAR_PROTO_ERR_NUMERIC;
        double maxscore=-INFINITY;
        for(size_t k=0;k<s->k;++k){
            double sq=0;
            const double *mu=s->mu+k*s->dim;
            for(size_t j=0;j<s->dim;++j){
                double diff=x[j]-mu[j];
                if(!isfinite(diff))return VMAR_PROTO_ERR_NUMERIC;
                sq+=diff*diff;
                if(!isfinite(sq))return VMAR_PROTO_ERR_NUMERIC;
            }
            size_t pos=i*s->k+k;
            dist[pos]=sqrt(sq);scores[pos]=-dist[pos];
            if(scores[pos]>maxscore)maxscore=scores[pos];
        }
        double denom=0;
        for(size_t k=0;k<s->k;++k){
            size_t pos=i*s->k+k;
            norm[pos]=exp((scores[pos]-maxscore)/s->temperature);
            denom+=norm[pos];
        }
        if(!isfinite(denom)||denom<=0)return VMAR_PROTO_ERR_NUMERIC;
        for(size_t k=0;k<s->k;++k)norm[i*s->k+k]/=denom;
    }
    memcpy(out->distances,dist,cells*sizeof(double));
    memcpy(out->scores,scores,cells*sizeof(double));
    memcpy(out->normalized_scores,norm,cells*sizeof(double));
    for(size_t i=0;i<q->sample_count;++i){
        size_t best=0;unsigned char tie=0;
        for(size_t k=1;k<s->k;++k){
            if(dist[i*s->k+k]<dist[i*s->k+best]){best=k;tie=0;}
            else if(dist[i*s->k+k]==dist[i*s->k+best])tie=1;
        }
        out->predicted_class_ids[i]=s->ids[best];out->tie_flags[i]=tie;
    }
    return VMAR_PROTO_OK;
}
