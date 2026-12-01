#ifndef VMAR_PT_F2_FIXTURE_H
#define VMAR_PT_F2_FIXTURE_H
#include "vmar_prototypes/calibration.h"

static const uint32_t pt_classes[]={11,22};
static const double pt_train_x[]={1,1,3,1,6,5,8,5};
static const uint32_t pt_train_y[]={11,11,22,22};
static const uint64_t pt_train_origin[]={101,102,201,202};
static const double pt_cal_x[]={2,1,2.5,1.5,7,5,7.5,5.5};
static const uint32_t pt_cal_y[]={11,11,22,22};
static const uint64_t pt_cal_origin[]={301,302,401,402};

static vmar_proto_status pt_fixture(vmar_proto_model **m,
                                    vmar_proto_calibration **c) {
    vmar_proto_config cfg={sizeof(cfg),2,2,pt_classes,"xy_v1",1.0};
    vmar_proto_dataset_view td={sizeof(td),pt_train_x,pt_train_y,4,2,2,"xy_v1"};
    vmar_proto_partition_view train={sizeof(train),td,pt_train_origin};
    vmar_proto_dataset_view cd={sizeof(cd),pt_cal_x,pt_cal_y,4,2,2,"xy_v1"};
    vmar_proto_partition_view cal={sizeof(cal),cd,pt_cal_origin};
    vmar_proto_calibration_config policy={sizeof(policy),0.25,0.25,0.9,2,1};
    *m=NULL;*c=NULL;
    vmar_proto_status st=vmar_proto_fit_new(&cfg,&td,m);
    if(st!=VMAR_PROTO_OK)return st;
    st=vmar_proto_calibrate_new(*m,&train,&cal,&policy,c);
    if(st!=VMAR_PROTO_OK){vmar_proto_model_destroy(*m);*m=NULL;}
    return st;
}
#endif
