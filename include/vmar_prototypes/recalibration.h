#ifndef VMAR_PROTOTYPES_RECALIBRATION_H
#define VMAR_PROTOTYPES_RECALIBRATION_H
#include "vmar_prototypes/incremental.h"
#ifdef __cplusplus
extern "C" {
#endif

/* PT-F3-F2 is additive; no changes to PT-F1/F2/F3-F1 math are required. */
typedef struct vmar_proto_revision_calibration vmar_proto_revision_calibration;

typedef struct vmar_proto_revision_calibration_description {
    size_t struct_size;
    uint64_t bound_revision;
    size_t training_rows, calibration_rows, correct_calibration_rows;
    size_t class_count;
    double score_floor, margin_floor;
    const double *class_radii; /* calibration-owned K elements */
    const char *schema_id;
} vmar_proto_revision_calibration_description;

/* Training reference must reconstruct the incremental model's class counts
 * and centroids (within 1e-12), and have unique/disjoint origin IDs.
 * Caller is responsible for completeness of its declared provenance universe.
 * On any failure *out = NULL; neither state nor inputs are mutated. */
vmar_proto_status vmar_proto_incremental_recalibrate_new(
    const vmar_proto_incremental_state *state,
    const vmar_proto_partition_view *training_reference,
    const vmar_proto_partition_view *calibration_reference,
    const vmar_proto_calibration_config *config,
    vmar_proto_revision_calibration **out);

vmar_proto_status vmar_proto_revision_calibration_describe(
    const vmar_proto_revision_calibration *calibration,
    vmar_proto_revision_calibration_description *out);

/* Rejected on a different revision OR any different model snapshot. Never
 * delegates to an unversioned PT-F2 calibration object. */
vmar_proto_status vmar_proto_incremental_decide_calibrated(
    const vmar_proto_incremental_state *state,
    const vmar_proto_revision_calibration *calibration,
    const vmar_proto_matrix_view *query,
    vmar_proto_decision *out);

void vmar_proto_revision_calibration_destroy(vmar_proto_revision_calibration *calibration);
#ifdef __cplusplus
}
#endif
#endif
