/* Sensor telemetry scenario; uses ALL four public layers.
 * The training reference consists of real accumulated rows, not synthetic
 * substitutes. Calibration rows have distinct origin IDs. */
#include "vmar_prototypes/recalibration.h"
#include <stdio.h>

int main(void) {
    const uint32_t catalog[]={11,22};
    const double initial[]={1,1,3,1,6,5,8,5};
    const uint32_t labels[]={11,11,22,22};
    const uint64_t origin[]={101,102,201,202};
    const uint64_t reserved[]={301,302,401,402};
    const vmar_proto_config config={sizeof(config),2,2,catalog,"telemetry_v1",1.0};
    const vmar_proto_dataset_view train={sizeof(train),initial,labels,4,2,2,"telemetry_v1"};
    vmar_proto_model *base=NULL;
    vmar_proto_incremental_state *s0=NULL,*s1=NULL;
    vmar_proto_revision_calibration *calibration=NULL;
    int ret=1;
    if(vmar_proto_fit_new(&config,&train,&base)!=VMAR_PROTO_OK)goto cleanup;
    const vmar_proto_incremental_init init={sizeof(init),base,origin,reserved,4};
    if(vmar_proto_incremental_from_model(&init,&s0)!=VMAR_PROTO_OK)goto cleanup;

    const double update_x[]={2,2,9,5};
    const uint32_t update_y[]={11,22};
    const uint64_t update_ids[]={601,602};
    const vmar_proto_dataset_view update_data={sizeof(update_data),update_x,update_y,2,2,2,"telemetry_v1"};
    const vmar_proto_incremental_batch batch={sizeof(batch),update_data,update_ids,1001};
    vmar_proto_incremental_receipt receipt={.struct_size=sizeof(receipt)};
    if(vmar_proto_incremental_update_new(s0,&batch,&s1,&receipt)!=VMAR_PROTO_OK)goto cleanup;
    if(receipt.new_revision!=1||receipt.calibration_state!=VMAR_PROTO_INCREMENTAL_STALE)goto cleanup;

    const double all_x[]={1,1,3,1,6,5,8,5,2,2,9,5};
    const uint32_t all_y[]={11,11,22,22,11,22};
    const uint64_t all_origin[]={101,102,201,202,601,602};
    const vmar_proto_dataset_view updated_training={sizeof(updated_training),all_x,all_y,6,2,2,"telemetry_v1"};
    const vmar_proto_partition_view reference={sizeof(reference),updated_training,all_origin};
    const double cal_x[]={2,1,2.5,1.5,7,5,7.5,5.5};
    const uint32_t cal_y[]={11,11,22,22};
    const vmar_proto_dataset_view cal_data={sizeof(cal_data),cal_x,cal_y,4,2,2,"telemetry_v1"};
    const vmar_proto_partition_view cal_view={sizeof(cal_view),cal_data,reserved};
    const vmar_proto_calibration_config policy={sizeof(policy),.25,.25,.90,2,1};
    if(vmar_proto_incremental_recalibrate_new(s1,&reference,&cal_view,&policy,&calibration)!=VMAR_PROTO_OK)goto cleanup;

    const double qx[]={2,1};
    const vmar_proto_matrix_view query={sizeof(query),qx,1,2,2,"telemetry_v1"};
    vmar_proto_decision decision={.struct_size=sizeof(decision)};
    if(vmar_proto_incremental_decide_calibrated(s1,calibration,&query,&decision)!=VMAR_PROTO_OK ||
       decision.kind!=VMAR_PROTO_ACCEPT)goto cleanup;
    printf("PT-C1 telemetry integration PASS: revision=%llu class=%u decision=%d\n",
           (unsigned long long)receipt.new_revision,decision.predicted_class_id,(int)decision.kind);
    ret=0;
cleanup:
    vmar_proto_revision_calibration_destroy(calibration);
    vmar_proto_incremental_destroy(s1);
    vmar_proto_incremental_destroy(s0);
    vmar_proto_model_destroy(base);
    return ret;
}
