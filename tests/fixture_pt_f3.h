#ifndef VMAR_F3_FIXTURE_H
#define VMAR_F3_FIXTURE_H
#include "vmar_prototypes/incremental.h"

static const double f3_train[]={1,1,3,1,6,5,8,5};
static const uint32_t f3_train_y[]={11,11,22,22};
static const uint32_t f3_classes[]={11,22};
static const uint64_t f3_train_ids[]={101,102,201,202};
static const uint64_t f3_reserved[]={301,302,401,402,501};
static const double f3_b1[]={2,2,9,5};
static const uint32_t f3_b1_y[]={11,22};
static const uint64_t f3_b1_ids[]={601,602};
static const double f3_b2[]={4,0,7,7};
static const uint32_t f3_b2_y[]={11,22};
static const uint64_t f3_b2_ids[]={603,604};
static const double f3_queries[]={2.5,1.5,4.5,3,7,6};

static vmar_proto_status f3_fixture(vmar_proto_model **model,
    vmar_proto_incremental_state **s0,vmar_proto_incremental_state **s1,
    vmar_proto_incremental_state **s2) {
    *model=NULL;*s0=NULL;*s1=NULL;*s2=NULL;
    vmar_proto_config cfg={sizeof(cfg),2,2,f3_classes,"xy_v1",1.0};
    vmar_proto_dataset_view td={sizeof(td),f3_train,f3_train_y,4,2,2,"xy_v1"};
    vmar_proto_status st=vmar_proto_fit_new(&cfg,&td,model);
    if(st!=VMAR_PROTO_OK)return st;
    vmar_proto_incremental_init init={sizeof(init),*model,f3_train_ids,f3_reserved,5};
    st=vmar_proto_incremental_from_model(&init,s0);
    if(st!=VMAR_PROTO_OK)return st;
    vmar_proto_dataset_view bd1={sizeof(bd1),f3_b1,f3_b1_y,2,2,2,"xy_v1"};
    vmar_proto_incremental_batch b1={sizeof(b1),bd1,f3_b1_ids,1001};
    vmar_proto_incremental_receipt r={.struct_size=sizeof(r)};
    st=vmar_proto_incremental_update_new(*s0,&b1,s1,&r);
    if(st!=VMAR_PROTO_OK)return st;
    vmar_proto_dataset_view bd2={sizeof(bd2),f3_b2,f3_b2_y,2,2,2,"xy_v1"};
    vmar_proto_incremental_batch b2={sizeof(b2),bd2,f3_b2_ids,1002};
    return vmar_proto_incremental_update_new(*s1,&b2,s2,&r);
}

static void f3_destroy(vmar_proto_model *m,vmar_proto_incremental_state *s0,
                       vmar_proto_incremental_state *s1,vmar_proto_incremental_state *s2) {
    vmar_proto_incremental_destroy(s2);vmar_proto_incremental_destroy(s1);
    vmar_proto_incremental_destroy(s0);vmar_proto_model_destroy(m);
}
#endif
