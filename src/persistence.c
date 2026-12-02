#define _POSIX_C_SOURCE 200809L
#include "vmar_prototypes/persistence.h"
#include "vmar_prototypes/detail/persistence_wire.h"
#include "persistence_private.h"
#define MAX_D UINT64_C(1000000)
#define MAX_K UINT64_C(4096)
#define MAX_KD UINT64_C(16000000)
static int shape(uint64_t d,uint64_t k){return d&&d<=MAX_D&&k&&k<=MAX_K&&k<=MAX_KD/d;}
static int probability(double v){return isfinite(v)&&v>=0&&v<=1;}
static int model_valid(const vmar_proto_model *m){
    if(!m||!shape(m->feature_dim,m->class_count)||!m->schema_id[0]||!memchr(m->schema_id,0,sizeof(m->schema_id))||!isfinite(m->temperature)||m->temperature<=0||!m->class_ids||!m->class_counts||!m->centroids)return 0;
    size_t total=0;
    for(size_t i=0;i<m->class_count;i++){
        if(!m->class_counts[i]||m->class_counts[i]>SIZE_MAX-total)return 0;
        total+=m->class_counts[i];
        for(size_t j=0;j<i;j++)if(m->class_ids[j]==m->class_ids[i])return 0;
    }
    if(total!=m->trained_samples)return 0;
    for(size_t i=0;i<m->feature_dim*m->class_count;i++)if(!isfinite(m->centroids[i]))return 0;
    return 1;
}
static void model_write(vmar_wire *w,const vmar_proto_model *m){
    vw_u(w,m->feature_dim);vw_u(w,m->class_count);vw_u(w,m->trained_samples);vw_s(w,m->schema_id);vw_d(w,m->temperature);
    for(size_t i=0;i<m->class_count;i++){vw_u(w,m->class_ids[i]);vw_u(w,m->class_counts[i]);}
    for(size_t i=0;i<m->feature_dim*m->class_count;i++)vw_d(w,m->centroids[i]);
}
uint64_t vmar_proto_internal_model_identity(const vmar_proto_model *m){vmar_wire w=vw_init(NULL);model_write(&w,m);return w.hash;}
static int cal_valid(const vmar_proto_model *m,const vmar_proto_calibration *c){
    if(!c)return 1;
    if(m->class_count<2||c->class_count!=m->class_count||strcmp(c->schema_id,m->schema_id)||!c->radii||!c->class_ids||c->model_identity!=vmar_proto_internal_model_identity(m)||!c->total||!c->correct||c->correct>c->total||c->config.struct_size!=sizeof(c->config)||!c->config.min_correct||c->config.min_correct>c->correct||!probability(c->score_floor)||!probability(c->margin_floor)||!probability(c->config.score_quantile)||!probability(c->config.margin_quantile)||!probability(c->config.radius_quantile)||c->cautious>1||c->config.allow_cautious!=c->cautious)return 0;
    for(size_t i=0;i<c->class_count;i++)if(c->class_ids[i]!=m->class_ids[i]||!isfinite(c->radii[i])||c->radii[i]<0)return 0;
    return 1;
}
static vmar_proto_status encode(vmar_wire *w,const vmar_proto_model *m,const vmar_proto_calibration *c){
    if(!model_valid(m)||!cal_valid(m,c))return VMAR_PROTO_ERR_STATE;
    vw_put(w,"VMARPT01",8);model_write(w,m);vw_u(w,c?1:0);
    if(c){vw_u(w,c->model_identity);vw_u(w,c->correct);vw_u(w,c->total);vw_d(w,c->score_floor);vw_d(w,c->margin_floor);vw_u(w,c->cautious);vw_d(w,c->config.score_quantile);vw_d(w,c->config.margin_quantile);vw_d(w,c->config.radius_quantile);vw_u(w,c->config.min_correct);for(size_t i=0;i<c->class_count;i++)vw_d(w,c->radii[i]);}
    return w->failed?VMAR_PROTO_ERR_STATE:VMAR_PROTO_OK;
}
vmar_proto_status vmar_proto_snapshot_identity(const vmar_proto_model *m,const vmar_proto_calibration *c,uint64_t *out){if(!out)return VMAR_PROTO_ERR_ARGUMENT;vmar_wire w=vw_init(NULL);vmar_proto_status s=encode(&w,m,c);if(!s)*out=w.hash;return s;}
vmar_proto_status vmar_proto_snapshot_calibration_config(const vmar_proto_model *m,const vmar_proto_calibration *c,vmar_proto_calibration_config *out){if(!out||out->struct_size!=sizeof(*out)||!c)return VMAR_PROTO_ERR_ARGUMENT;if(!model_valid(m)||!cal_valid(m,c))return VMAR_PROTO_ERR_STATE;*out=c->config;return VMAR_PROTO_OK;}
vmar_proto_status vmar_proto_snapshot_write(FILE *f,const vmar_proto_model *m,const vmar_proto_calibration *c){if(!f)return VMAR_PROTO_ERR_ARGUMENT;vmar_wire w=vw_init(f);vmar_proto_status s=encode(&w,m,c);if(s)return s;vw_finish(&w);return w.failed?VMAR_PROTO_ERR_STATE:VMAR_PROTO_OK;}
vmar_proto_status vmar_proto_snapshot_read(FILE *f,vmar_proto_model **out,vmar_proto_calibration **outc){
    if(!out||!outc)return VMAR_PROTO_ERR_ARGUMENT;
    *out=NULL;*outc=NULL;if(!f)return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_status st=VMAR_PROTO_ERR_STATE;vmar_proto_model *m=NULL;vmar_proto_calibration *c=NULL;vmar_wire w=vw_init(f);
    if(!vw_magic(&w,"VMARPT01",8))goto fail;
    uint64_t d=vw_read_u(&w),k=vw_read_u(&w),n=vw_read_u(&w);
    if(w.failed||!shape(d,k)||n>SIZE_MAX||!n)goto fail;
    m=calloc(1,sizeof(*m));if(!m){st=VMAR_PROTO_ERR_ALLOC;goto fail;}
    m->feature_dim=(size_t)d;m->class_count=(size_t)k;m->trained_samples=(size_t)n;
    if(!vw_read_s(&w,m->schema_id,sizeof(m->schema_id)))goto fail;
    m->temperature=vw_read_d(&w);
    m->class_ids=malloc((size_t)k*sizeof(*m->class_ids));m->class_counts=malloc((size_t)k*sizeof(*m->class_counts));m->centroids=malloc((size_t)(k*d)*sizeof(double));
    if(!m->class_ids||!m->class_counts||!m->centroids){st=VMAR_PROTO_ERR_ALLOC;goto fail;}
    for(size_t i=0;i<k;i++){uint64_t id=vw_read_u(&w),ct=vw_read_u(&w);if(w.failed||id>UINT32_MAX||ct>SIZE_MAX)goto fail;m->class_ids[i]=(uint32_t)id;m->class_counts[i]=(size_t)ct;}
    for(size_t i=0;i<k*d;i++){m->centroids[i]=vw_read_d(&w);if(w.failed)goto fail;}
    uint64_t present=vw_read_u(&w);if(w.failed||present>1||!model_valid(m))goto fail;
    if(present){
        c=calloc(1,sizeof(*c));if(!c){st=VMAR_PROTO_ERR_ALLOC;goto fail;}c->class_count=(size_t)k;
        c->model_identity=vw_read_u(&w);uint64_t correct=vw_read_u(&w),total=vw_read_u(&w);
        c->score_floor=vw_read_d(&w);c->margin_floor=vw_read_d(&w);uint64_t cautious=vw_read_u(&w);
        c->config.struct_size=sizeof(c->config);c->config.score_quantile=vw_read_d(&w);c->config.margin_quantile=vw_read_d(&w);c->config.radius_quantile=vw_read_d(&w);uint64_t min=vw_read_u(&w);
        if(w.failed||correct>SIZE_MAX||total>SIZE_MAX||min>SIZE_MAX||cautious>1)goto fail;
        c->correct=(size_t)correct;c->total=(size_t)total;c->cautious=(unsigned char)cautious;c->config.min_correct=(size_t)min;c->config.allow_cautious=c->cautious;
        strcpy(c->schema_id,m->schema_id);c->class_ids=malloc((size_t)k*sizeof(*c->class_ids));c->radii=malloc((size_t)k*sizeof(double));
        if(!c->class_ids||!c->radii){st=VMAR_PROTO_ERR_ALLOC;goto fail;}memcpy(c->class_ids,m->class_ids,(size_t)k*sizeof(*c->class_ids));
        for(size_t i=0;i<k;i++){c->radii[i]=vw_read_d(&w);if(w.failed)goto fail;}
    }
    if(!vw_check(&w)||!cal_valid(m,c))goto fail;
    *out=m;*outc=c;return VMAR_PROTO_OK;
fail: vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(c);return st;
}
vmar_proto_status vmar_proto_snapshot_save(const char *path,const vmar_proto_model *m,const vmar_proto_calibration *c){char *tmp=NULL;FILE *f=vw_open_atomic(path,&tmp);if(!f)return VMAR_PROTO_ERR_STATE;vmar_proto_status s=vmar_proto_snapshot_write(f,m,c);if(!vw_close_atomic(f,tmp,path,!s))return s?s:VMAR_PROTO_ERR_STATE;return s;}
vmar_proto_status vmar_proto_snapshot_load(const char *path,vmar_proto_model **out,vmar_proto_calibration **outc){if(!out||!outc)return VMAR_PROTO_ERR_ARGUMENT;*out=NULL;*outc=NULL;if(!path)return VMAR_PROTO_ERR_ARGUMENT;FILE *f=fopen(path,"rb");if(!f)return VMAR_PROTO_ERR_STATE;vmar_proto_status s=vmar_proto_snapshot_read(f,out,outc);if(!s&&(fgetc(f)!=EOF||ferror(f)))s=VMAR_PROTO_ERR_STATE;if(fclose(f)!=0&&!s)s=VMAR_PROTO_ERR_STATE;if(s){vmar_proto_model_destroy(*out);vmar_proto_calibration_destroy(*outc);*out=NULL;*outc=NULL;}return s;}
