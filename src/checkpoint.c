#define _POSIX_C_SOURCE 200809L
#include "vmar_prototypes/checkpoint.h"
#include "vmar_prototypes/detail/persistence_wire.h"
#include "persistence_private.h"
#include "incremental_private.h"
#define MAX_LEDGER 1000000u
static void ledger_write(vmar_wire *w,const vmar_proto_incremental_state *s){
    vw_put(w,"VMARPI01",8);vw_u(w,s->revision);vw_u(w,s->origin_n);vw_u(w,s->reserved_n);vw_u(w,s->event_n);
    for(size_t i=0;i<s->origin_n;i++)vw_u(w,s->origins[i]);
    for(size_t i=0;i<s->reserved_n;i++)vw_u(w,s->reserved[i]);
    for(size_t i=0;i<s->event_n;i++){vw_u(w,s->events[i]);vw_u(w,s->event_sizes[i]);}
}
uint64_t vmar_proto_internal_ledger_identity(const vmar_proto_incremental_state *s){vmar_wire w=vw_init(NULL);ledger_write(&w,s);return w.hash;}
vmar_proto_status vmar_proto_incremental_ledger(const vmar_proto_incremental_state *s,vmar_proto_ledger *out){if(!s||!out||out->struct_size!=sizeof(*out))return VMAR_PROTO_ERR_ARGUMENT;*out=(vmar_proto_ledger){sizeof(*out),s->origin_n,s->reserved_n,s->event_n,s->origins,s->reserved,s->events,s->event_sizes,vmar_proto_internal_ledger_identity(s)};return VMAR_PROTO_OK;}
static int cmp_u(const void *a,const void *b){uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return (x>y)-(x<y);}
static int valid_ids(const uint64_t *a,size_t n,const uint64_t *b,size_t m){
    if(n+m==0)return 1;
    uint64_t *x=malloc((n+m)*sizeof(*x));if(!x)return 0;
    if(n)memcpy(x,a,n*sizeof(*x));if(m)memcpy(x+n,b,m*sizeof(*x));qsort(x,n+m,sizeof(*x),cmp_u);
    int ok=x[0]!=0;for(size_t i=1;i<n+m;i++)if(x[i]==x[i-1])ok=0;free(x);return ok;
}
static int valid_ledger(const vmar_proto_incremental_state *s){
    if(!s||s->origin_n!=s->n||!s->origin_n||s->origin_n>MAX_LEDGER||s->reserved_n>MAX_LEDGER||s->event_n>MAX_LEDGER||s->revision!=s->event_n)return 0;
    size_t added=0;for(size_t i=0;i<s->event_n;i++){if(!s->event_sizes[i]||s->event_sizes[i]>=s->n-added)return 0;added+=s->event_sizes[i];}
    return valid_ids(s->origins,s->origin_n,s->reserved,s->reserved_n)&&valid_ids(s->events,s->event_n,NULL,0);
}
static int matched(const vmar_proto_incremental_state *s,const vmar_proto_revision_calibration *c){
    return !c||(c->revision==s->revision&&c->ledger_identity==vmar_proto_internal_ledger_identity(s)&&c->k==s->k&&c->d==s->dim&&c->n_train==s->n&&c->temperature==s->temperature&&!strcmp(c->schema,s->schema)&&!memcmp(c->ids,s->ids,s->k*sizeof(uint32_t))&&!memcmp(c->counts,s->counts,s->k*sizeof(size_t))&&!memcmp(c->centroids,s->mu,s->k*s->dim*sizeof(double)));
}
vmar_proto_status vmar_proto_incremental_project(const vmar_proto_incremental_state *s,const vmar_proto_revision_calibration *c,vmar_proto_model **out,vmar_proto_calibration **outc){
    if(!out||!outc)return VMAR_PROTO_ERR_ARGUMENT;*out=NULL;*outc=NULL;
    if(!valid_ledger(s)||!matched(s,c))return VMAR_PROTO_ERR_STATE;
    vmar_proto_model *m=calloc(1,sizeof(*m));vmar_proto_calibration *k=NULL;if(!m)return VMAR_PROTO_ERR_ALLOC;
    m->feature_dim=s->dim;m->class_count=s->k;m->trained_samples=s->n;m->temperature=s->temperature;strcpy(m->schema_id,s->schema);
    m->class_ids=malloc(s->k*sizeof(uint32_t));m->class_counts=malloc(s->k*sizeof(size_t));m->centroids=malloc(s->k*s->dim*sizeof(double));
    if(!m->class_ids||!m->class_counts||!m->centroids)goto fail;
    memcpy(m->class_ids,s->ids,s->k*sizeof(uint32_t));memcpy(m->class_counts,s->counts,s->k*sizeof(size_t));memcpy(m->centroids,s->mu,s->k*s->dim*sizeof(double));
    if(c){k=calloc(1,sizeof(*k));if(!k)goto fail;k->class_count=s->k;k->correct=c->n_correct;k->total=c->n_cal;k->score_floor=c->score_floor;k->margin_floor=c->margin_floor;k->cautious=c->cautious;k->config=c->config;k->model_identity=vmar_proto_internal_model_identity(m);strcpy(k->schema_id,s->schema);k->class_ids=malloc(s->k*sizeof(uint32_t));k->radii=malloc(s->k*sizeof(double));if(!k->class_ids||!k->radii)goto fail;memcpy(k->class_ids,s->ids,s->k*sizeof(uint32_t));memcpy(k->radii,c->radii,s->k*sizeof(double));}
    uint64_t id;if(vmar_proto_snapshot_identity(m,k,&id)){vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(k);return VMAR_PROTO_ERR_STATE;}*out=m;*outc=k;return VMAR_PROTO_OK;
fail:vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(k);return VMAR_PROTO_ERR_ALLOC;
}
vmar_proto_status vmar_proto_checkpoint_write(FILE *f,const vmar_proto_incremental_state *s,const vmar_proto_revision_calibration *c){
    if(!f)return VMAR_PROTO_ERR_ARGUMENT;vmar_proto_model *m=NULL;vmar_proto_calibration *k=NULL;vmar_proto_status rc=vmar_proto_incremental_project(s,c,&m,&k);if(rc)return rc;
    uint64_t id=0;rc=vmar_proto_snapshot_identity(m,k,&id);vmar_wire w=vw_init(f);ledger_write(&w,s);vw_u(&w,id);vw_finish(&w);if(!rc)rc=w.failed?VMAR_PROTO_ERR_STATE:vmar_proto_snapshot_write(f,m,k);vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(k);return rc;
}
vmar_proto_status vmar_proto_checkpoint_read(FILE *f,vmar_proto_incremental_state **out,vmar_proto_revision_calibration **outc){
    if(!out||!outc)return VMAR_PROTO_ERR_ARGUMENT;*out=NULL;*outc=NULL;if(!f)return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_status rc=VMAR_PROTO_ERR_STATE;vmar_proto_model *m=NULL;vmar_proto_calibration *k=NULL;vmar_proto_incremental_state *s=NULL;vmar_proto_revision_calibration *c=NULL;
    vmar_wire w=vw_init(f);if(!vw_magic(&w,"VMARPI01",8))goto done;
    uint64_t rev=vw_read_u(&w),n=vw_read_u(&w),r=vw_read_u(&w),e=vw_read_u(&w);if(w.failed||!n||n>MAX_LEDGER||r>MAX_LEDGER||e>MAX_LEDGER||rev!=e)goto done;
    s=calloc(1,sizeof(*s));if(!s){rc=VMAR_PROTO_ERR_ALLOC;goto done;}s->revision=rev;s->n=s->origin_n=(size_t)n;s->reserved_n=(size_t)r;s->event_n=(size_t)e;
    s->origins=malloc(n*sizeof(uint64_t));s->reserved=malloc((r?r:1)*sizeof(uint64_t));s->events=malloc((e?e:1)*sizeof(uint64_t));s->event_sizes=malloc((e?e:1)*sizeof(size_t));if(!s->origins||!s->reserved||!s->events||!s->event_sizes){rc=VMAR_PROTO_ERR_ALLOC;goto done;}
    for(size_t i=0;i<n;i++)s->origins[i]=vw_read_u(&w);for(size_t i=0;i<r;i++)s->reserved[i]=vw_read_u(&w);for(size_t i=0;i<e;i++){s->events[i]=vw_read_u(&w);uint64_t z=vw_read_u(&w);if(z>SIZE_MAX)goto done;s->event_sizes[i]=(size_t)z;}
    uint64_t id=vw_read_u(&w),actual=0;if(!vw_check(&w)||!valid_ledger(s)||vmar_proto_snapshot_read(f,&m,&k)||vmar_proto_snapshot_identity(m,k,&actual)||id!=actual||m->trained_samples!=n)goto done;
    s->dim=m->feature_dim;s->k=m->class_count;s->temperature=m->temperature;strcpy(s->schema,m->schema_id);s->ids=m->class_ids;m->class_ids=NULL;s->counts=m->class_counts;m->class_counts=NULL;s->mu=m->centroids;m->centroids=NULL;s->calibration_state=rev?VMAR_PROTO_INCREMENTAL_STALE:VMAR_PROTO_INCREMENTAL_UNCALIBRATED;
    if(k){c=calloc(1,sizeof(*c));if(!c){rc=VMAR_PROTO_ERR_ALLOC;goto done;}c->revision=rev;c->k=s->k;c->d=s->dim;c->n_train=s->n;c->n_cal=k->total;c->n_correct=k->correct;c->temperature=s->temperature;c->score_floor=k->score_floor;c->margin_floor=k->margin_floor;c->cautious=k->cautious;c->config=k->config;c->ledger_identity=vmar_proto_internal_ledger_identity(s);strcpy(c->schema,s->schema);c->ids=malloc(s->k*sizeof(uint32_t));c->counts=malloc(s->k*sizeof(size_t));c->centroids=malloc(s->k*s->dim*sizeof(double));c->radii=malloc(s->k*sizeof(double));if(!c->ids||!c->counts||!c->centroids||!c->radii){rc=VMAR_PROTO_ERR_ALLOC;goto done;}memcpy(c->ids,s->ids,s->k*sizeof(uint32_t));memcpy(c->counts,s->counts,s->k*sizeof(size_t));memcpy(c->centroids,s->mu,s->k*s->dim*sizeof(double));memcpy(c->radii,k->radii,s->k*sizeof(double));}
    rc=VMAR_PROTO_OK;*out=s;*outc=c;s=NULL;c=NULL;
done:vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(k);vmar_proto_incremental_destroy(s);vmar_proto_revision_calibration_destroy(c);return rc;
}
vmar_proto_status vmar_proto_checkpoint_save(const char *path,const vmar_proto_incremental_state *s,const vmar_proto_revision_calibration *c){char *tmp=NULL;FILE *f=vw_open_atomic(path,&tmp);if(!f)return VMAR_PROTO_ERR_STATE;vmar_proto_status rc=vmar_proto_checkpoint_write(f,s,c);if(!vw_close_atomic(f,tmp,path,!rc))return rc?rc:VMAR_PROTO_ERR_STATE;return rc;}
vmar_proto_status vmar_proto_checkpoint_load(const char *path,vmar_proto_incremental_state **s,vmar_proto_revision_calibration **c){if(!s||!c)return VMAR_PROTO_ERR_ARGUMENT;*s=NULL;*c=NULL;if(!path)return VMAR_PROTO_ERR_ARGUMENT;FILE *f=fopen(path,"rb");if(!f)return VMAR_PROTO_ERR_STATE;vmar_proto_status rc=vmar_proto_checkpoint_read(f,s,c);if(!rc&&(fgetc(f)!=EOF||ferror(f)))rc=VMAR_PROTO_ERR_STATE;if(fclose(f)!=0&&!rc)rc=VMAR_PROTO_ERR_STATE;if(rc){vmar_proto_incremental_destroy(*s);vmar_proto_revision_calibration_destroy(*c);*s=NULL;*c=NULL;}return rc;}
