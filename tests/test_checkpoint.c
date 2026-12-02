#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#include "fixture_pt_f3_f2.h"
#include "vmar_prototypes/checkpoint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"checkpoint FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
    vmar_proto_model *m=NULL;vmar_proto_incremental_state *s0=NULL,*s1=NULL,*s2=NULL,*s=NULL,*next=NULL;vmar_proto_revision_calibration *c1=NULL,*c2=NULL,*c=NULL;
    CHECK(!f3_fixture(&m,&s0,&s1,&s2));CHECK(!f32_calibrate(s1,1,&c1));CHECK(!f32_calibrate(s2,2,&c2));
    char dir[]="/tmp/vmar_pt_checkpoint_XXXXXX";CHECK(mkdtemp(dir));char path[256],bad[256],uncal[256];snprintf(path,sizeof(path),"%s/one.pti",dir);snprintf(bad,sizeof(bad),"%s/bad.pti",dir);snprintf(uncal,sizeof(uncal),"%s/stale.pti",dir);
    CHECK(vmar_proto_checkpoint_save(bad,s2,c1)!=VMAR_PROTO_OK&&access(bad,F_OK)!=0);CHECK(!vmar_proto_checkpoint_save(path,s1,c1));CHECK(vmar_proto_checkpoint_save(path,s1,c1)!=VMAR_PROTO_OK);
    CHECK(!vmar_proto_checkpoint_load(path,&s,&c)&&c);vmar_proto_ledger a={.struct_size=sizeof(a)},b={.struct_size=sizeof(b)};CHECK(!vmar_proto_incremental_ledger(s1,&a)&&!vmar_proto_incremental_ledger(s,&b)&&a.identity==b.identity&&b.event_count==1&&b.event_sizes[0]==2&&b.events[0]==1001);
    vmar_proto_matrix_view q={sizeof(q),f32_queries,1,2,2,"xy_v1"};vmar_proto_decision d={.struct_size=sizeof(d)},e={.struct_size=sizeof(e)};CHECK(!vmar_proto_incremental_decide_calibrated(s1,c1,&q,&d)&&!vmar_proto_incremental_decide_calibrated(s,c,&q,&e));CHECK(d.kind==e.kind&&d.reason==e.reason&&d.predicted_class_id==e.predicted_class_id&&d.best_score==e.best_score&&d.margin==e.margin&&d.winning_distance==e.winning_distance&&d.winning_radius==e.winning_radius);
    vmar_proto_dataset_view bd={sizeof(bd),f3_b2,f3_b2_y,2,2,2,"xy_v1"};vmar_proto_incremental_batch batch={sizeof(batch),bd,f3_b2_ids,1001};vmar_proto_incremental_receipt receipt={.struct_size=sizeof(receipt)};CHECK(vmar_proto_incremental_update_new(s,&batch,&next,&receipt)!=VMAR_PROTO_OK&&next==NULL);batch.event_id=1002;batch.origin_ids=f3_b1_ids;CHECK(vmar_proto_incremental_update_new(s,&batch,&next,&receipt)!=VMAR_PROTO_OK&&next==NULL);batch.origin_ids=f3_reserved;CHECK(vmar_proto_incremental_update_new(s,&batch,&next,&receipt)!=VMAR_PROTO_OK&&next==NULL);batch.origin_ids=f3_b2_ids;CHECK(!vmar_proto_incremental_update_new(s,&batch,&next,&receipt)&&receipt.new_revision==2);
    CHECK(vmar_proto_incremental_decide_calibrated(next,c,&q,&e)!=VMAR_PROTO_OK);CHECK(!vmar_proto_checkpoint_save(uncal,next,NULL));vmar_proto_incremental_state *u=NULL;vmar_proto_revision_calibration *uc=NULL;CHECK(!vmar_proto_checkpoint_load(uncal,&u,&uc)&&!uc);vmar_proto_incremental_description ud={.struct_size=sizeof(ud)};CHECK(!vmar_proto_incremental_describe(u,&ud)&&ud.revision==2&&ud.calibration_state==VMAR_PROTO_INCREMENTAL_STALE);
    vmar_proto_revision_calibration *newc=NULL;CHECK(!f32_calibrate(u,2,&newc));vmar_proto_model *p=NULL,*p2=NULL;vmar_proto_calibration *k=NULL,*k2=NULL;uint64_t id=0,id2=0;CHECK(!vmar_proto_incremental_project(u,newc,&p,&k)&&!vmar_proto_incremental_project(s2,c2,&p2,&k2)&&!vmar_proto_snapshot_identity(p,k,&id)&&!vmar_proto_snapshot_identity(p2,k2,&id2)&&id==id2);
    /* Wrong provenance with identical features and labels must fail. */
    uint64_t fake[]={101,102,201,202,601,602,603,999};vmar_proto_dataset_view td={sizeof(td),f32_train2,f32_labels2,8,2,2,"xy_v1"},cd={sizeof(cd),f32_cal,f32_cal_labels,4,2,2,"xy_v1"};vmar_proto_partition_view tr={sizeof(tr),td,fake},ca={sizeof(ca),cd,f32_cal_origins};vmar_proto_calibration_config cfg={sizeof(cfg),.25,.25,.9,2,1};vmar_proto_revision_calibration *invalid=NULL;CHECK(vmar_proto_incremental_recalibrate_new(u,&tr,&ca,&cfg,&invalid)!=VMAR_PROTO_OK&&!invalid);
    FILE *f=fopen(path,"rb"),*g=fopen(bad,"wb");CHECK(f&&g);int ch;size_t pos=0;while((ch=fgetc(f))!=EOF){if(pos++==30)ch^=1;fputc(ch,g);}fclose(f);fclose(g);vmar_proto_incremental_state *failed=NULL;CHECK(vmar_proto_checkpoint_load(bad,&failed,&invalid)!=VMAR_PROTO_OK&&!failed&&!invalid);
    vmar_proto_model_destroy(p);vmar_proto_model_destroy(p2);vmar_proto_calibration_destroy(k);vmar_proto_calibration_destroy(k2);vmar_proto_revision_calibration_destroy(newc);vmar_proto_incremental_destroy(u);vmar_proto_incremental_destroy(next);vmar_proto_incremental_destroy(s);vmar_proto_revision_calibration_destroy(c);vmar_proto_revision_calibration_destroy(c1);vmar_proto_revision_calibration_destroy(c2);f3_destroy(m,s0,s1,s2);unlink(path);unlink(bad);unlink(uncal);rmdir(dir);puts("O5-E native checkpoint PASS: ledger, exact restoration, replay/reserved/stale rejection, recalibration, equivalence, corruption");return 0;
}
