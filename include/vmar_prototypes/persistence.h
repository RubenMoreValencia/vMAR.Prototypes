#ifndef VMAR_PROTOTYPES_PERSISTENCE_H
#define VMAR_PROTOTYPES_PERSISTENCE_H
#include "vmar_prototypes/calibration.h"
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
/* V1 persists an immutable fitted model and optional matched static calibration.
 * No fitting is performed during restoration. Outputs are NULL on failure.
 * A NULL calibration is a model-only snapshot, not operational for calibrated
 * decisions. Revision/incremental handles are deliberately not serialized.
 * Schema/class order/counts/centroids/temperature and calibration configuration,
 * floors/radii are exact binary64. Bounded reader: D<=1e6, K<=4096, K*D<=16e6.
 * FNV checksum is for accidental corruption only. Save refuses overwrite.
 * Stream API writes/reads one framed record, caller handles stream lifetime/EOF. */
vmar_proto_status vmar_proto_snapshot_write(FILE *stream,const vmar_proto_model *model,const vmar_proto_calibration *calibration);
vmar_proto_status vmar_proto_snapshot_read(FILE *stream,vmar_proto_model **model,vmar_proto_calibration **calibration);
vmar_proto_status vmar_proto_snapshot_save(const char *path,const vmar_proto_model *model,const vmar_proto_calibration *calibration);
vmar_proto_status vmar_proto_snapshot_load(const char *path,vmar_proto_model **model,vmar_proto_calibration **calibration);
/* Identity of complete native snapshot, for binding a consumer envelope. Not cryptographic. */
vmar_proto_status vmar_proto_snapshot_identity(const vmar_proto_model *model,const vmar_proto_calibration *calibration,uint64_t *out);
/* Read original calibration policy; verifies exact native model identity. */
vmar_proto_status vmar_proto_snapshot_calibration_config(const vmar_proto_model *model,const vmar_proto_calibration *calibration,vmar_proto_calibration_config *out);
#ifdef __cplusplus
}
#endif
#endif
