#include "fixture_pt_f2.h"
#include <math.h>
#include <stdio.h>

static int assertions=0;
#define CHECK(x) do { ++assertions; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)

int main(void) {
    vmar_proto_model *m=NULL;vmar_proto_calibration *c=NULL;
    CHECK(pt_fixture(&m,&c)==VMAR_PROTO_OK);
    CHECK(m!=NULL && c!=NULL);
    vmar_proto_calibration_description cd={.struct_size=sizeof(cd)};
    CHECK(vmar_proto_calibration_describe(c,&cd)==VMAR_PROTO_OK);
    CHECK(cd.correct_calibration_rows==4);
    CHECK(cd.calibration_rows==4);
    CHECK(fabs(cd.class_radii[0]-1)<1e-14);
    CHECK(fabs(cd.class_radii[1]-1)<1e-14);
    CHECK(cd.score_floor>0.5 && cd.score_floor<1);
    CHECK(cd.margin_floor>0 && cd.margin_floor<1);
    const double x[]={2,1};
    vmar_proto_matrix_view q={sizeof(q),x,1,2,2,"xy_v1"};
    vmar_proto_decision result={.struct_size=sizeof(result)};
    CHECK(vmar_proto_decide(m,c,&q,&result)==VMAR_PROTO_OK);
    CHECK(result.kind==VMAR_PROTO_ACCEPT);
    CHECK(result.reason==VMAR_PROTO_REASON_CONFIDENT);
    CHECK(result.predicted_class_id==11);
    const double edge[]={3,1};q.features=edge;
    CHECK(vmar_proto_decide(m,c,&q,&result)==VMAR_PROTO_OK);
    CHECK(result.kind==VMAR_PROTO_CAUTIOUS_ACCEPT);
    CHECK(result.reason==VMAR_PROTO_REASON_GEOMETRIC_CAUTION);
    const double far[]={4.5,3};q.features=far;
    CHECK(vmar_proto_decide(m,c,&q,&result)==VMAR_PROTO_OK);
    CHECK(result.kind==VMAR_PROTO_REJECT);
    CHECK(result.reason==VMAR_PROTO_REASON_OUTSIDE_POLICY);

    /* Geometric extension: no change to legacy decisions or diagnostics. */
    const double outside[]={-3,-3};q.features=outside;
    CHECK(vmar_proto_decide(m,c,&q,&result)==VMAR_PROTO_OK);
    CHECK(result.kind==VMAR_PROTO_ACCEPT && result.winning_distance>result.winning_radius);
    vmar_proto_decision gated={.struct_size=sizeof(gated)};
    CHECK(vmar_proto_decide_geometric(m,c,&q,1.0,&gated)==VMAR_PROTO_OK);
    CHECK(gated.kind==VMAR_PROTO_REJECT && gated.reason==VMAR_PROTO_REASON_GEOMETRIC_GATE);
    CHECK(gated.best_score==result.best_score && gated.margin==result.margin && gated.predicted_class_id==result.predicted_class_id);
    CHECK(vmar_proto_decide_geometric(m,c,&q,10.0,&gated)==VMAR_PROTO_OK && gated.kind==VMAR_PROTO_ACCEPT);
    CHECK(vmar_proto_decide_geometric(m,c,&q,0.0,&gated)==VMAR_PROTO_ERR_ARGUMENT);
    CHECK(vmar_proto_decide_geometric(m,c,&q,NAN,&gated)==VMAR_PROTO_ERR_ARGUMENT);
    q.features=x;
    CHECK(vmar_proto_decide_geometric(m,c,&q,1.0,&gated)==VMAR_PROTO_OK && gated.kind==VMAR_PROTO_ACCEPT);
    q.features=edge;
    CHECK(vmar_proto_decide_geometric(m,c,&q,1.0,&gated)==VMAR_PROTO_OK && gated.kind==VMAR_PROTO_CAUTIOUS_ACCEPT);
    q.features=far;
    CHECK(vmar_proto_decide_geometric(m,c,&q,1.0,&gated)==VMAR_PROTO_OK && gated.kind==VMAR_PROTO_REJECT);
    q.schema_id="wrong_schema";
    CHECK(vmar_proto_decide(m,c,&q,&result)==VMAR_PROTO_ERR_SCHEMA);

    vmar_proto_dataset_view td={sizeof(td),pt_train_x,pt_train_y,4,2,2,"xy_v1"};
    vmar_proto_partition_view train={sizeof(train),td,pt_train_origin};
    vmar_proto_dataset_view cdataset={sizeof(cdataset),pt_cal_x,pt_cal_y,4,2,2,"xy_v1"};
    vmar_proto_partition_view cal={sizeof(cal),cdataset,pt_cal_origin};
    vmar_proto_calibration_config policy={sizeof(policy),.25,.25,.9,2,1};
    vmar_proto_calibration *other=(vmar_proto_calibration *)0x1;
    cal.origin_ids=pt_train_origin;
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL);
    cal.origin_ids=pt_cal_origin;
    cal.data.schema_id="wrong_schema";
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_ERR_SCHEMA);
    cal.data.schema_id="xy_v1";
    policy.min_correct=5;
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL);
    policy.min_correct=2;policy.score_quantile=1.1;
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_ERR_ARGUMENT);
    policy.score_quantile=.25;
    const uint32_t wrong_labels[]={22,22,11,11};
    cal.data.class_ids=wrong_labels;
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL);
    cal.data.class_ids=pt_cal_y;
    policy.allow_cautious=0;
    CHECK(vmar_proto_calibrate_new(m,&train,&cal,&policy,&other)==VMAR_PROTO_OK);
    q.schema_id="xy_v1";q.features=edge;
    CHECK(vmar_proto_decide(m,other,&q,&result)==VMAR_PROTO_OK);
    CHECK(result.kind==VMAR_PROTO_REJECT);
    vmar_proto_calibration_destroy(other);

    /* K=1 is valid PT-F1 math but cannot invent a top-two margin in PT-F2. */
    const uint32_t one_class[]={11};
    vmar_proto_config cfg1={sizeof(cfg1),2,1,one_class,"xy_v1",1.0};
    vmar_proto_model *m1=NULL;
    CHECK(vmar_proto_fit_new(&cfg1,&td,&m1)==VMAR_PROTO_ERR_CLASS);
    const double ones_x[]={1,1,3,1};
    const uint32_t ones_y[]={11,11};
    vmar_proto_dataset_view ones={sizeof(ones),ones_x,ones_y,2,2,2,"xy_v1"};
    CHECK(vmar_proto_fit_new(&cfg1,&ones,&m1)==VMAR_PROTO_OK);
    vmar_proto_partition_view train1={sizeof(train1),ones,pt_train_origin};
    vmar_proto_dataset_view cal1={sizeof(cal1),ones_x,ones_y,2,2,2,"xy_v1"};
    vmar_proto_partition_view partition1={sizeof(partition1),cal1,pt_cal_origin};
    CHECK(vmar_proto_calibrate_new(m1,&train1,&partition1,&policy,&other)==VMAR_PROTO_ERR_STATE);
    CHECK(other==NULL);
    vmar_proto_model_destroy(m1);
    vmar_proto_calibration_destroy(c);vmar_proto_model_destroy(m);
    printf("PT-F2 C23 calibration contracts PASS: assertions=%d\n",assertions);
    return 0;
}
