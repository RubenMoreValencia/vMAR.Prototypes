/* Darwin exposes mkdtemp under its full feature namespace in strict C23. */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#include "vmar_prototypes/persistence.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void fit(vmar_proto_model **m,vmar_proto_calibration **c,double shift){
    double tx[]={0+shift,0,.1+shift,.1,1+shift,1,.9+shift,.9};uint32_t y[]={20,20,10,10},ids[]={20,10};uint64_t t[]={1,2,3,4},v[]={5,6,7,8};
    double cx[]={.02+shift,.02,.08+shift,.08,.98+shift,.98,.92+shift,.92};
    vmar_proto_config cfg={sizeof(cfg),2,2,ids,"persistence_fixture_v1",.5};
    vmar_proto_dataset_view train={sizeof(train),tx,y,4,2,2,cfg.schema_id},cal={sizeof(cal),cx,y,4,2,2,cfg.schema_id};
    vmar_proto_partition_view tp={sizeof(tp),train,t},cp={sizeof(cp),cal,v};
    vmar_proto_calibration_config pc={sizeof(pc),.25,.25,.9,4,1};
    CHECK(!vmar_proto_fit_new(&cfg,&train,m));CHECK(!vmar_proto_calibrate_new(*m,&tp,&cp,&pc,c));
}
static void receipt(const vmar_proto_model *m,const vmar_proto_calibration *c,vmar_proto_decision out[4]){
    double q[][2]={{.05,.05},{.95,.95},{.5,.5},{-.2,0}};
    for(size_t i=0;i<4;i++){vmar_proto_matrix_view v={sizeof(v),q[i],1,2,2,"persistence_fixture_v1"};out[i].struct_size=sizeof(out[i]);CHECK(!vmar_proto_decide_geometric(m,c,&v,.8,&out[i]));}
}
static void equal(const vmar_proto_decision *a,const vmar_proto_decision *b){CHECK(a->predicted_class_id==b->predicted_class_id&&a->kind==b->kind&&a->reason==b->reason&&a->best_score==b->best_score&&a->margin==b->margin&&a->winning_distance==b->winning_distance&&a->winning_radius==b->winning_radius);}
static void corrupt(const char *a,const char *b,int mode){FILE *f=fopen(a,"rb"),*g=fopen(b,"wb");CHECK(f&&g);int x;size_t i=0;while((x=fgetc(f))!=EOF){if(mode==1&&i==40)x^=1;if(mode==2&&i==50)break;CHECK(fputc(x,g)!=EOF);i++;}if(mode==3)CHECK(fputc(0,g)!=EOF);fclose(f);fclose(g);}
int main(void){char dir[]="/tmp/vmar_pt_o5_XXXXXX";CHECK(mkdtemp(dir));char a[256],b[256],bad[256];snprintf(a,sizeof(a),"%s/model.pt",dir);snprintf(b,sizeof(b),"%s/uncal.pt",dir);snprintf(bad,sizeof(bad),"%s/bad.pt",dir);
    vmar_proto_model *m=NULL,*other=NULL,*loaded=NULL;vmar_proto_calibration *c=NULL,*oc=NULL,*lc=NULL;fit(&m,&c,0);fit(&other,&oc,.2);
    vmar_proto_decision before[4],after[4];receipt(m,c,before);uint64_t h1=0,h2=0;CHECK(!vmar_proto_snapshot_identity(m,c,&h1));
    CHECK(vmar_proto_snapshot_save(bad,other,c)!=VMAR_PROTO_OK);CHECK(access(bad,F_OK)!=0);
    CHECK(!vmar_proto_snapshot_save(a,m,c));CHECK(vmar_proto_snapshot_save(a,m,c)!=VMAR_PROTO_OK);
    CHECK(!vmar_proto_snapshot_save(b,m,NULL));vmar_proto_model_destroy(m);vmar_proto_calibration_destroy(c);m=NULL;c=NULL;
    CHECK(!vmar_proto_snapshot_load(a,&loaded,&lc));CHECK(!vmar_proto_snapshot_identity(loaded,lc,&h2)&&h1==h2);receipt(loaded,lc,after);for(size_t i=0;i<4;i++)equal(&before[i],&after[i]);
    vmar_proto_calibration_config cfg={.struct_size=sizeof(cfg)};CHECK(!vmar_proto_snapshot_calibration_config(loaded,lc,&cfg)&&cfg.min_correct==4&&cfg.radius_quantile==.9&&cfg.allow_cautious==1);
    vmar_proto_model_destroy(loaded);vmar_proto_calibration_destroy(lc);loaded=NULL;lc=NULL;
    CHECK(!vmar_proto_snapshot_load(b,&loaded,&lc)&&loaded&&!lc);vmar_proto_model_destroy(loaded);loaded=NULL;
    for(int i=1;i<=3;i++){corrupt(a,bad,i);CHECK(vmar_proto_snapshot_load(bad,&loaded,&lc)!=VMAR_PROTO_OK&&!loaded&&!lc);unlink(bad);}
    vmar_proto_model_destroy(other);vmar_proto_calibration_destroy(oc);unlink(a);unlink(b);rmdir(dir);puts("O5 native snapshot PASS: exact decisions, model-only, mismatch, corruption, truncation, trailing bytes and no overwrite");return 0;}
