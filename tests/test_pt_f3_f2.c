#include "fixture_pt_f3_f2.h"
#include <math.h>
#include <stdio.h>

static unsigned checks=0;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"PT-F3-F2 FAIL line=%d: %s\n",__LINE__,#x);return 1;}}while(0)

int main(void) {
    vmar_proto_model *m=NULL;vmar_proto_incremental_state *s0=NULL,*s1=NULL,*s2=NULL;
    CHECK(f3_fixture(&m,&s0,&s1,&s2)==VMAR_PROTO_OK);
    vmar_proto_revision_calibration *c1=NULL,*c2=NULL,*bad=NULL;
    CHECK(f32_calibrate(s1,1,&c1)==VMAR_PROTO_OK);
    CHECK(f32_calibrate(s2,2,&c2)==VMAR_PROTO_OK);
    vmar_proto_revision_calibration_description d1={.struct_size=sizeof(d1)};
    vmar_proto_revision_calibration_description d2={.struct_size=sizeof(d2)};
    CHECK(vmar_proto_revision_calibration_describe(c1,&d1)==VMAR_PROTO_OK);
    CHECK(vmar_proto_revision_calibration_describe(c2,&d2)==VMAR_PROTO_OK);
    CHECK(d1.bound_revision==1 && d2.bound_revision==2);
    CHECK(d1.training_rows==6 && d2.training_rows==8);
    CHECK(d1.correct_calibration_rows==4 && d2.correct_calibration_rows==4);
    CHECK(d1.score_floor>.5 && d2.score_floor>.5);
    CHECK(d1.margin_floor>0 && d2.margin_floor>0);
    CHECK(d2.class_radii[0]>0 && d2.class_radii[1]>0);
    vmar_proto_matrix_view q={sizeof(q),f32_queries,1,2,2,"xy_v1"};
    vmar_proto_decision out={.struct_size=sizeof(out)};
    CHECK(vmar_proto_incremental_decide_calibrated(s1,c1,&q,&out)==VMAR_PROTO_OK);
    CHECK(out.kind==VMAR_PROTO_ACCEPT);
    CHECK(vmar_proto_incremental_decide_calibrated(s2,c2,&q,&out)==VMAR_PROTO_OK);
    CHECK(out.kind==VMAR_PROTO_ACCEPT);
    out.predicted_class_id=999;
    CHECK(vmar_proto_incremental_decide_calibrated(s2,c1,&q,&out)==VMAR_PROTO_ERR_STATE);
    CHECK(out.predicted_class_id==999);
    CHECK(vmar_proto_incremental_decide_calibrated(s1,c2,&q,&out)==VMAR_PROTO_ERR_STATE);
    /* Same revision number is insufficient: snapshot centroids/counts must match. */
    vmar_proto_dataset_view alternate_data={sizeof(alternate_data),f3_b2,f3_b2_y,2,2,2,"xy_v1"};
    vmar_proto_incremental_batch alternate={sizeof(alternate),alternate_data,f3_b2_ids,4001};
    vmar_proto_incremental_receipt alternative_receipt={.struct_size=sizeof(alternative_receipt)};
    vmar_proto_incremental_state *alternate_state=NULL;
    CHECK(vmar_proto_incremental_update_new(s0,&alternate,&alternate_state,&alternative_receipt)==VMAR_PROTO_OK);
    CHECK(vmar_proto_incremental_decide_calibrated(alternate_state,c1,&q,&out)==VMAR_PROTO_ERR_STATE);
    vmar_proto_incremental_destroy(alternate_state);
    q.schema_id="bad_schema";
    CHECK(vmar_proto_incremental_decide_calibrated(s2,c2,&q,&out)==VMAR_PROTO_ERR_SCHEMA);
    q.schema_id="xy_v1";

    vmar_proto_dataset_view td={sizeof(td),f32_train2,f32_labels2,8,2,2,"xy_v1"};
    vmar_proto_partition_view train={sizeof(train),td,f32_origins2};
    vmar_proto_dataset_view cd={sizeof(cd),f32_cal,f32_cal_labels,4,2,2,"xy_v1"};
    vmar_proto_partition_view cal={sizeof(cal),cd,f32_cal_origins};
    vmar_proto_calibration_config cfg={sizeof(cfg),.25,.25,.9,2,1};
    CHECK(vmar_proto_incremental_recalibrate_new(s1,&train,&cal,&cfg,&bad)==VMAR_PROTO_ERR_STATE);
    CHECK(bad==NULL);
    const uint64_t overlapping[]={101,302,401,402};cal.origin_ids=overlapping;
    CHECK(vmar_proto_incremental_recalibrate_new(s2,&train,&cal,&cfg,&bad)==VMAR_PROTO_ERR_STATE);
    cal.origin_ids=f32_cal_origins;
    const double wrong_data[]={2,1,3,1,6,5,8,5,2,2,9,5,4,0,7,7};
    train.data.features=wrong_data;
    CHECK(vmar_proto_incremental_recalibrate_new(s2,&train,&cal,&cfg,&bad)==VMAR_PROTO_ERR_STATE);
    train.data.features=f32_train2;
    cfg.min_correct=5;
    CHECK(vmar_proto_incremental_recalibrate_new(s2,&train,&cal,&cfg,&bad)==VMAR_PROTO_ERR_STATE);
    cfg.min_correct=2;cfg.score_quantile=1.1;
    CHECK(vmar_proto_incremental_recalibrate_new(s2,&train,&cal,&cfg,&bad)==VMAR_PROTO_ERR_ARGUMENT);
    CHECK(bad==NULL);
    vmar_proto_revision_calibration_destroy(c1);
    vmar_proto_revision_calibration_destroy(c2);
    f3_destroy(m,s0,s1,s2);
    printf("PT-F3-F2 C23 revision calibration contracts PASS: assertions=%u\n",checks);
    return 0;
}
