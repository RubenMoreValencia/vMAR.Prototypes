#ifndef VMAR_F3_F2_FIXTURE_H
#define VMAR_F3_F2_FIXTURE_H
#include "fixture_pt_f3.h"
#include "vmar_prototypes/recalibration.h"

static const double f32_train1[]={1,1,3,1,6,5,8,5,2,2,9,5};
static const uint32_t f32_labels1[]={11,11,22,22,11,22};
static const uint64_t f32_origins1[]={101,102,201,202,601,602};
static const double f32_train2[]={1,1,3,1,6,5,8,5,2,2,9,5,4,0,7,7};
static const uint32_t f32_labels2[]={11,11,22,22,11,22,11,22};
static const uint64_t f32_origins2[]={101,102,201,202,601,602,603,604};
static const double f32_cal[]={2,1,2.5,1.5,7,5,7.5,5.5};
static const uint32_t f32_cal_labels[]={11,11,22,22};
static const uint64_t f32_cal_origins[]={301,302,401,402};
static const double f32_queries[]={2,1,3,1,4.5,3,7,5,5,4};

static vmar_proto_status f32_calibrate(const vmar_proto_incremental_state *state,
                                      size_t step,vmar_proto_revision_calibration **out) {
    const double *x=step==1?f32_train1:f32_train2;
    const uint32_t *y=step==1?f32_labels1:f32_labels2;
    const uint64_t *ids=step==1?f32_origins1:f32_origins2;
    size_t n=step==1?6:8;
    vmar_proto_dataset_view td={sizeof(td),x,y,n,2,2,"xy_v1"};
    vmar_proto_partition_view train={sizeof(train),td,ids};
    vmar_proto_dataset_view cd={sizeof(cd),f32_cal,f32_cal_labels,4,2,2,"xy_v1"};
    vmar_proto_partition_view cal={sizeof(cal),cd,f32_cal_origins};
    vmar_proto_calibration_config cfg={sizeof(cfg),.25,.25,.9,2,1};
    return vmar_proto_incremental_recalibrate_new(state,&train,&cal,&cfg,out);
}
#endif
