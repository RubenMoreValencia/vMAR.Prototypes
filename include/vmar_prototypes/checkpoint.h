#ifndef VMAR_PROTO_CHECKPOINT_H
#define VMAR_PROTO_CHECKPOINT_H
#include "vmar_prototypes/recalibration.h"
#include "vmar_prototypes/persistence.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Borrowed immutable ledger, event_sizes partitions the appended origin suffix.
 * Initial origins must be supplied by the caller, not inferred from a centroid. */
typedef struct vmar_proto_ledger {
    size_t struct_size, origin_count, reserved_count, event_count;
    const uint64_t *origins, *reserved, *events;
    const size_t *event_sizes;
    uint64_t identity;
} vmar_proto_ledger;
vmar_proto_status vmar_proto_incremental_ledger(const vmar_proto_incremental_state *,vmar_proto_ledger *);
/* Exact independent static projection; no refit. Optional revision calibration
 * MUST match the state and ledger. Projection does not carry revision history. */
vmar_proto_status vmar_proto_incremental_project(const vmar_proto_incremental_state *,const vmar_proto_revision_calibration *,vmar_proto_model **,vmar_proto_calibration **);
/* VMARPI01: bounded portable state + ledger + optional matching calibration.
 * File save is atomic/no-overwrite. Stream reads one record. */
vmar_proto_status vmar_proto_checkpoint_write(FILE *,const vmar_proto_incremental_state *,const vmar_proto_revision_calibration *);
vmar_proto_status vmar_proto_checkpoint_read(FILE *,vmar_proto_incremental_state **,vmar_proto_revision_calibration **);
vmar_proto_status vmar_proto_checkpoint_save(const char *,const vmar_proto_incremental_state *,const vmar_proto_revision_calibration *);
vmar_proto_status vmar_proto_checkpoint_load(const char *,vmar_proto_incremental_state **,vmar_proto_revision_calibration **);
#ifdef __cplusplus
}
#endif
#endif
