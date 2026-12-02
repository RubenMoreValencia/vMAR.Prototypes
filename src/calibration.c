#include "vmar_prototypes/calibration.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "persistence_private.h"


static int compare_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double quantile7(double *a, size_t n, double p) {
    qsort(a, n, sizeof(*a), compare_double);
    double h = (double)(n - 1) * p;
    size_t lo = (size_t)floor(h);
    if (lo >= n - 1) return a[n - 1];
    double t = h - (double)lo;
    return a[lo] + t * (a[lo + 1] - a[lo]);
}

static int valid_partition(const vmar_proto_partition_view *p,
                           const vmar_proto_description *d) {
    if (!p || p->struct_size != sizeof(*p) || !p->origin_ids ||
        p->data.struct_size != sizeof(p->data) || !p->data.features ||
        !p->data.class_ids || !p->data.schema_id ||
        p->data.sample_count == 0 || p->data.feature_dim != d->feature_dim ||
        p->data.row_stride < d->feature_dim) return 0;
    return 1;
}

static size_t class_index(const vmar_proto_description *d, uint32_t id) {
    for (size_t k=0; k<d->class_count; ++k)
        if (d->class_ids[k] == id) return k;
    return d->class_count;
}

static vmar_proto_status predict_one(const vmar_proto_model *model,
                                     const double *row, const vmar_proto_description *d,
                                     double *dist, double *scores, double *prob,
                                     double *work, uint32_t *winner) {
    vmar_proto_matrix_view q={sizeof(q),row,1,d->feature_dim,d->feature_dim,d->schema_id};
    unsigned char tie=0;
    vmar_proto_output_view o={sizeof(o),dist,scores,prob,winner,&tie,d->class_count,1};
    return vmar_proto_predict_batch(model,&q,&o,work,3*d->class_count);
}

vmar_proto_status vmar_proto_calibrate_new(
    const vmar_proto_model *model, const vmar_proto_partition_view *train,
    const vmar_proto_partition_view *cal,
    const vmar_proto_calibration_config *cfg, vmar_proto_calibration **out) {
    if (!out) return VMAR_PROTO_ERR_ARGUMENT;
    *out=NULL;
    if (!model || !cfg || cfg->struct_size != sizeof(*cfg) ||
        !isfinite(cfg->score_quantile) || !isfinite(cfg->margin_quantile) ||
        !isfinite(cfg->radius_quantile) || cfg->score_quantile < 0 ||
        cfg->score_quantile > 1 || cfg->margin_quantile < 0 ||
        cfg->margin_quantile > 1 || cfg->radius_quantile < 0 ||
        cfg->radius_quantile > 1 || cfg->min_correct == 0)
        return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_description d={.struct_size=sizeof(d)};
    vmar_proto_status st=vmar_proto_model_describe(model,&d);
    if (st != VMAR_PROTO_OK) return st;
    if (!valid_partition(train,&d) || !valid_partition(cal,&d))
        return VMAR_PROTO_ERR_ARGUMENT;
    if (strcmp(train->data.schema_id,d.schema_id) ||
        strcmp(cal->data.schema_id,d.schema_id)) return VMAR_PROTO_ERR_SCHEMA;
    if (d.class_count < 2) return VMAR_PROTO_ERR_STATE; /* no meaningful top-two margin */
    for (size_t i=0;i<train->data.sample_count;++i)
        for (size_t j=0;j<cal->data.sample_count;++j)
            if (train->origin_ids[i] == cal->origin_ids[j]) return VMAR_PROTO_ERR_STATE;
    if (train->data.sample_count > SIZE_MAX / d.class_count ||
        d.class_count > SIZE_MAX / (4*sizeof(double))) return VMAR_PROTO_ERR_CAPACITY;
    size_t n=train->data.sample_count, nc=cal->data.sample_count, k=d.class_count;
    double *scratch=calloc(6*k+2*nc+n,sizeof(double));
    size_t *counts=calloc(k,sizeof(size_t));
    vmar_proto_calibration *c=calloc(1,sizeof(*c));
    if (!scratch || !counts || !c) { free(scratch);free(counts);free(c); return VMAR_PROTO_ERR_ALLOC; }
    c->radii=calloc(k,sizeof(double)); c->class_ids=calloc(k,sizeof(uint32_t));
    if (!c->radii || !c->class_ids) { st=VMAR_PROTO_ERR_ALLOC; goto fail; }
    double *dist=scratch, *score=dist+k, *prob=score+k, *work=prob+k;
    double *rvalues=work+3*k, *bestvals=rvalues+n, *margins=bestvals+nc;
    /* Training rows are used ONLY for within-class geometry. */
    for (size_t i=0;i<n;++i) {
        size_t idx=class_index(&d,train->data.class_ids[i]);
        if (idx == k) { st=VMAR_PROTO_ERR_CLASS; goto fail; }
        uint32_t pred=0;
        st=predict_one(model,train->data.features+i*train->data.row_stride,
                       &d,dist,score,prob,work,&pred);
        if (st != VMAR_PROTO_OK) goto fail;
        /* Store grouped radii using an extra pass after counts are known. */
        counts[idx]++;
    }
    for (size_t cls=0;cls<k;++cls) {
        if (!counts[cls]) { st=VMAR_PROTO_ERR_EMPTY_CLASS; goto fail; }
        size_t used=0;
        for (size_t i=0;i<n;++i) if (train->data.class_ids[i]==d.class_ids[cls]) {
            uint32_t pred=0;
            st=predict_one(model,train->data.features+i*train->data.row_stride,
                           &d,dist,score,prob,work,&pred);
            if (st != VMAR_PROTO_OK) goto fail;
            rvalues[used++]=dist[cls];
        }
        c->radii[cls]=quantile7(rvalues,used,cfg->radius_quantile);
    }
    size_t correct=0;
    for (size_t i=0;i<nc;++i) {
        if (class_index(&d,cal->data.class_ids[i])==k) { st=VMAR_PROTO_ERR_CLASS; goto fail; }
        uint32_t pred=0;
        st=predict_one(model,cal->data.features+i*cal->data.row_stride,
                       &d,dist,score,prob,work,&pred);
        if (st != VMAR_PROTO_OK) goto fail;
        if (pred != cal->data.class_ids[i]) continue;
        size_t win=class_index(&d,pred);
        double runner=0;
        for (size_t j=0;j<k;++j) if (j!=win && prob[j]>runner) runner=prob[j];
        bestvals[correct]=prob[win];
        margins[correct]=prob[win]-runner;
        ++correct;
    }
    if (correct < cfg->min_correct) { st=VMAR_PROTO_ERR_STATE; goto fail; }
    c->score_floor=quantile7(bestvals,correct,cfg->score_quantile);
    c->margin_floor=quantile7(margins,correct,cfg->margin_quantile);
    c->correct=correct;c->total=nc;c->class_count=k;c->cautious=cfg->allow_cautious?1:0;
    c->model_identity=vmar_proto_internal_model_identity(model);
    c->config=*cfg; c->config.allow_cautious=c->cautious;
    memcpy(c->class_ids,d.class_ids,k*sizeof(uint32_t));
    memcpy(c->schema_id,d.schema_id,strlen(d.schema_id)+1);
    free(scratch);free(counts);*out=c;return VMAR_PROTO_OK;
fail:
    free(scratch);free(counts);vmar_proto_calibration_destroy(c);return st;
}

vmar_proto_status vmar_proto_calibration_describe(
    const vmar_proto_calibration *c, vmar_proto_calibration_description *out) {
    if (!c || !out || out->struct_size!=sizeof(*out)) return VMAR_PROTO_ERR_ARGUMENT;
    out->correct_calibration_rows=c->correct;out->calibration_rows=c->total;
    out->class_count=c->class_count;out->score_floor=c->score_floor;
    out->margin_floor=c->margin_floor;out->class_radii=c->radii;
    out->schema_id=c->schema_id;return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_decide(const vmar_proto_model *model,
    const vmar_proto_calibration *c, const vmar_proto_matrix_view *query,
    vmar_proto_decision *out) {
    if (!model || !c || !query || !out || out->struct_size!=sizeof(*out) ||
        query->struct_size!=sizeof(*query) || query->sample_count!=1 ||
        !query->features || !query->schema_id) return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_description d={.struct_size=sizeof(d)};
    vmar_proto_status st=vmar_proto_model_describe(model,&d);
    if (st!=VMAR_PROTO_OK) return st;
    if (query->feature_dim!=d.feature_dim || query->row_stride<d.feature_dim)
        return VMAR_PROTO_ERR_DIMENSION;
    if (strcmp(query->schema_id,d.schema_id) || strcmp(c->schema_id,d.schema_id))
        return VMAR_PROTO_ERR_SCHEMA;
    if (d.class_count != c->class_count || d.class_count<2) return VMAR_PROTO_ERR_STATE;
    for(size_t j=0;j<d.class_count;++j)
        if(d.class_ids[j]!=c->class_ids[j]) return VMAR_PROTO_ERR_CLASS;
    size_t k=d.class_count;
    double *buf=calloc(6*k,sizeof(double));
    if (!buf) return VMAR_PROTO_ERR_ALLOC;
    double *dist=buf,*score=dist+k,*prob=score+k,*work=prob+k;
    uint32_t pred=0;
    st=predict_one(model,query->features,&d,dist,score,prob,work,&pred);
    if (st!=VMAR_PROTO_OK) { free(buf);return st; }
    size_t win=class_index(&d,pred);
    double runner=0;
    for(size_t j=0;j<k;++j) if(j!=win && prob[j]>runner) runner=prob[j];
    vmar_proto_decision result={0};result.struct_size=sizeof(result);
    result.predicted_class_id=pred;result.best_score=prob[win];
    result.margin=prob[win]-runner;result.winning_distance=dist[win];
    result.winning_radius=c->radii[win];
    if(result.best_score>=c->score_floor && result.margin>=c->margin_floor) {
        result.kind=VMAR_PROTO_ACCEPT;result.reason=VMAR_PROTO_REASON_CONFIDENT;
    } else if(c->cautious && result.winning_distance<=result.winning_radius) {
        result.kind=VMAR_PROTO_CAUTIOUS_ACCEPT;
        result.reason=VMAR_PROTO_REASON_GEOMETRIC_CAUTION;
    } else {
        result.kind=VMAR_PROTO_REJECT;result.reason=VMAR_PROTO_REASON_OUTSIDE_POLICY;
    }
    *out=result;free(buf);return VMAR_PROTO_OK;
}

void vmar_proto_calibration_destroy(vmar_proto_calibration *c) {
    if(!c)return;
    free(c->radii);free(c->class_ids);free(c);
}

/* PT-F2 additive geometric policy, preserving all legacy prediction math. */
vmar_proto_status vmar_proto_decide_geometric(
    const vmar_proto_model *model, const vmar_proto_calibration *calibration,
    const vmar_proto_matrix_view *query, double lambda, vmar_proto_decision *out) {
    if (!isfinite(lambda) || lambda <= 0 || !out || out->struct_size!=sizeof(*out))
        return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_decision result={.struct_size=sizeof(result)};
    vmar_proto_status st=vmar_proto_decide(model,calibration,query,&result);
    if(st!=VMAR_PROTO_OK)return st;
    if(!isfinite(result.winning_radius) || result.winning_radius<0 ||
       !isfinite(result.winning_distance) || result.winning_distance<0)
        return VMAR_PROTO_ERR_NUMERIC;
    /* Long double avoids overflow in usual platforms; an overflowing positive
       product is greater than every finite double distance, hence admissible. */
    if(result.kind==VMAR_PROTO_ACCEPT &&
       (long double)result.winning_distance>(long double)lambda*result.winning_radius) {
        result.kind=VMAR_PROTO_REJECT;
        result.reason=VMAR_PROTO_REASON_GEOMETRIC_GATE;
    }
    *out=result;
    return VMAR_PROTO_OK;
}
