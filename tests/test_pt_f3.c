#include "fixture_pt_f3.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"PT-F3 FAIL line %d: %s\n",__LINE__,#x);return 1;} }while(0)
static int close_num(double a,double b){return fabs(a-b)<=1e-12+1e-12*fmax(fabs(a),fabs(b));}

int main(void) {
    vmar_proto_model *m=NULL;
    vmar_proto_incremental_state *s0=NULL,*s1=NULL,*s2=NULL,*other=NULL;
    CHECK(f3_fixture(&m,&s0,&s1,&s2)==VMAR_PROTO_OK);
    vmar_proto_incremental_description d0={.struct_size=sizeof(d0)};
    vmar_proto_incremental_description d1={.struct_size=sizeof(d1)};
    vmar_proto_incremental_description d2={.struct_size=sizeof(d2)};
    CHECK(vmar_proto_incremental_describe(s0,&d0)==VMAR_PROTO_OK);
    CHECK(vmar_proto_incremental_describe(s1,&d1)==VMAR_PROTO_OK);
    CHECK(vmar_proto_incremental_describe(s2,&d2)==VMAR_PROTO_OK);
    CHECK(d0.revision==0 && d1.revision==1 && d2.revision==2);
    CHECK(d0.trained_samples==4 && d1.trained_samples==6 && d2.trained_samples==8);
    CHECK(d0.calibration_state==VMAR_PROTO_INCREMENTAL_UNCALIBRATED);
    CHECK(d1.calibration_state==VMAR_PROTO_INCREMENTAL_STALE);
    CHECK(d2.calibration_state==VMAR_PROTO_INCREMENTAL_STALE);
    CHECK(d0.class_counts[0]==2 && d0.class_counts[1]==2);
    CHECK(d2.class_counts[0]==4 && d2.class_counts[1]==4);
    CHECK(close_num(d2.centroids[0],2.5));
    CHECK(close_num(d2.centroids[1],1));
    CHECK(close_num(d2.centroids[2],7.5));
    CHECK(close_num(d2.centroids[3],5.5));
    CHECK(d1.committed_event_count==1 && d2.committed_event_count==2);
    CHECK(d2.tracked_origin_count==8);
    /* Same four new observations in one event: state equivalent after refit. */
    const double joined[]={2,2,9,5,4,0,7,7};
    const uint32_t joined_labels[]={11,22,11,22};
    const uint64_t joined_origins[]={601,602,603,604};
    vmar_proto_dataset_view jd={sizeof(jd),joined,joined_labels,4,2,2,"xy_v1"};
    vmar_proto_incremental_batch combined={sizeof(combined),jd,joined_origins,8001};
    vmar_proto_incremental_receipt joined_receipt={.struct_size=sizeof(joined_receipt)};
    CHECK(vmar_proto_incremental_update_new(s0,&combined,&other,&joined_receipt)==VMAR_PROTO_OK);
    vmar_proto_incremental_description djoined={.struct_size=sizeof(djoined)};
    CHECK(vmar_proto_incremental_describe(other,&djoined)==VMAR_PROTO_OK);
    CHECK(djoined.revision==1 && djoined.trained_samples==8);
    for(size_t i=0;i<4;++i)CHECK(close_num(djoined.centroids[i],d2.centroids[i]));
    CHECK(joined_receipt.old_revision==0 && joined_receipt.new_revision==1);
    vmar_proto_incremental_destroy(other);other=NULL;

    /* Exact independent PT-F1 refit on concatenated rows (no synthetic rows). */
    const double all[]={1,1,3,1,6,5,8,5,2,2,9,5,4,0,7,7};
    const uint32_t labels[]={11,11,22,22,11,22,11,22};
    vmar_proto_config cfg={sizeof(cfg),2,2,f3_classes,"xy_v1",1.0};
    vmar_proto_dataset_view td={sizeof(td),all,labels,8,2,2,"xy_v1"};
    vmar_proto_model *full=NULL;
    CHECK(vmar_proto_fit_new(&cfg,&td,&full)==VMAR_PROTO_OK);
    vmar_proto_description ref={.struct_size=sizeof(ref)};
    CHECK(vmar_proto_model_describe(full,&ref)==VMAR_PROTO_OK);
    for(size_t i=0;i<4;++i)CHECK(close_num(d2.centroids[i],ref.centroids[i]));
    vmar_proto_matrix_view q={sizeof(q),f3_queries,3,2,2,"xy_v1"};
    double a[6],b[6],c[6],wa[18],ar[6],br[6],cr[6],wb[18];
    uint32_t pa[3],pb[3];unsigned char ta[3],tb[3];
    vmar_proto_output_view oa={sizeof(oa),a,b,c,pa,ta,6,3};
    vmar_proto_output_view ob={sizeof(ob),ar,br,cr,pb,tb,6,3};
    CHECK(vmar_proto_incremental_predict_batch(s2,&q,&oa,wa,18)==VMAR_PROTO_OK);
    CHECK(vmar_proto_predict_batch(full,&q,&ob,wb,18)==VMAR_PROTO_OK);
    for(size_t i=0;i<6;++i){CHECK(close_num(a[i],ar[i]));CHECK(close_num(b[i],br[i]));CHECK(close_num(c[i],cr[i]));}
    for(size_t i=0;i<3;++i){CHECK(pa[i]==pb[i]);CHECK(ta[i]==tb[i]);}

    /* Transactional failures, unchanged receipt and parent revision. */
    vmar_proto_dataset_view bd={sizeof(bd),f3_b1,f3_b1_y,2,2,2,"xy_v1"};
    vmar_proto_incremental_batch batch={sizeof(batch),bd,f3_b1_ids,1001};
    vmar_proto_incremental_receipt receipt={.struct_size=sizeof(receipt),.event_id=999};
    CHECK(vmar_proto_incremental_update_new(s1,&batch,&other,&receipt)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL && receipt.event_id==999);
    batch.event_id=3001;
    CHECK(vmar_proto_incremental_update_new(s2,&batch,&other,&receipt)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL);
    const uint64_t reserved[]={301,302};batch.origin_ids=reserved;
    CHECK(vmar_proto_incremental_update_new(s2,&batch,&other,&receipt)==VMAR_PROTO_ERR_STATE);
    batch.origin_ids=f3_b1_ids;
    batch.data.schema_id="another_schema";
    CHECK(vmar_proto_incremental_update_new(s2,&batch,&other,&receipt)==VMAR_PROTO_ERR_SCHEMA);
    batch.data.schema_id="xy_v1";
    const uint64_t new_origins[]={701,702};
    batch.origin_ids=new_origins;
    const uint32_t unknown[]={99,22};batch.data.class_ids=unknown;
    CHECK(vmar_proto_incremental_update_new(s2,&batch,&other,&receipt)==VMAR_PROTO_ERR_CLASS);
    batch.data.class_ids=f3_b1_y;
    const double nanrows[]={NAN,0,9,5};batch.data.features=nanrows;
    CHECK(vmar_proto_incremental_update_new(s2,&batch,&other,&receipt)==VMAR_PROTO_ERR_NUMERIC);
    CHECK(other==NULL && receipt.event_id==999);
    CHECK(d2.revision==2 && d2.trained_samples==8);
    vmar_proto_incremental_destroy(other);
    vmar_proto_model_destroy(full);f3_destroy(m,s0,s1,s2);
    printf("PT-F3-F1 C23 incremental contracts PASS: assertions=%u\n",checks);
    return 0;
}
