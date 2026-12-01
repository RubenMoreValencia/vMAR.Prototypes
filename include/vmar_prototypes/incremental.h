#ifndef VMAR_PROTOTYPES_INCREMENTAL_H
#define VMAR_PROTOTYPES_INCREMENTAL_H
#include "vmar_prototypes/calibration.h"
#ifdef __cplusplus
extern "C" {
#endif

/* PT-F3-F1 additive state: PT-F1 and PT-F2 files and ABI remain frozen. */
typedef struct vmar_proto_incremental_state vmar_proto_incremental_state;
typedef enum vmar_proto_incremental_calibration_state {
    VMAR_PROTO_INCREMENTAL_UNCALIBRATED = 0,
    VMAR_PROTO_INCREMENTAL_STALE = 1
} vmar_proto_incremental_calibration_state;

typedef struct vmar_proto_incremental_init {
    size_t struct_size;
    const vmar_proto_model *base_model;
    const uint64_t *train_origin_ids; /* exactly base model trained_samples */
    const uint64_t *reserved_origin_ids; /* calibration and final test */
    size_t reserved_origin_count;
} vmar_proto_incremental_init;

typedef struct vmar_proto_incremental_batch {
    size_t struct_size;
    vmar_proto_dataset_view data;
    const uint64_t *origin_ids; /* one per row, unique and not previously used */
    uint64_t event_id;          /* nonzero and previously unseen */
} vmar_proto_incremental_batch;

typedef struct vmar_proto_incremental_description {
    size_t struct_size;
    size_t feature_dim, class_count, trained_samples;
    uint64_t revision;
    const uint32_t *class_ids;
    const size_t *class_counts;
    const double *centroids;
    const char *schema_id;
    double temperature;
    size_t tracked_origin_count, committed_event_count;
    vmar_proto_incremental_calibration_state calibration_state;
} vmar_proto_incremental_description;

typedef struct vmar_proto_incremental_receipt {
    size_t struct_size;
    uint64_t event_id, old_revision, new_revision;
    size_t added_samples;
    vmar_proto_incremental_calibration_state calibration_state;
} vmar_proto_incremental_receipt;

/* Takes deep copy of PT-F1 descriptive state; no ownership of base_model. */
vmar_proto_status vmar_proto_incremental_from_model(
    const vmar_proto_incremental_init *init,
    vmar_proto_incremental_state **out_state);

/* Transactional copy-on-write. On failure *out_next == NULL and *receipt
 * remains unchanged. Old state and its ledger are never modified. */
vmar_proto_status vmar_proto_incremental_update_new(
    const vmar_proto_incremental_state *prior,
    const vmar_proto_incremental_batch *batch,
    vmar_proto_incremental_state **out_next,
    vmar_proto_incremental_receipt *receipt);

vmar_proto_status vmar_proto_incremental_describe(
    const vmar_proto_incremental_state *state,
    vmar_proto_incremental_description *out);

/* Equivalent PT-F1 query/output layout and atomic output guarantee. */
vmar_proto_status vmar_proto_incremental_predict_batch(
    const vmar_proto_incremental_state *state,
    const vmar_proto_matrix_view *query,
    vmar_proto_output_view *out,
    double *workspace, size_t workspace_doubles);

/* Deliberately no calibrated-decision API at F3-F1: any update leaves policy
 * STALE. New independent recalibration belongs to next gate. */
void vmar_proto_incremental_destroy(vmar_proto_incremental_state *state);
#ifdef __cplusplus
}
#endif
#endif
