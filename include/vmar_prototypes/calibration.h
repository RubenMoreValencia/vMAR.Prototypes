#ifndef VMAR_PROTOTYPES_CALIBRATION_H
#define VMAR_PROTOTYPES_CALIBRATION_H

#include "vmar_prototypes/prototypes.h"
#ifdef __cplusplus
extern "C" {
#endif

/* PT-F2 is additive: the PT-F1 mathematical ABI and implementation are unchanged. */
typedef struct vmar_proto_calibration vmar_proto_calibration;

typedef enum vmar_proto_decision_kind {
    VMAR_PROTO_ACCEPT = 1,
    VMAR_PROTO_CAUTIOUS_ACCEPT = 2,
    VMAR_PROTO_REJECT = 3,
    VMAR_PROTO_NOT_OPERATIONAL = 4
} vmar_proto_decision_kind;

typedef enum vmar_proto_decision_reason {
    VMAR_PROTO_REASON_CONFIDENT = 1,
    VMAR_PROTO_REASON_GEOMETRIC_CAUTION = 2,
    VMAR_PROTO_REASON_OUTSIDE_POLICY = 3,
    VMAR_PROTO_REASON_NOT_CALIBRATED = 4,
    VMAR_PROTO_REASON_GEOMETRIC_GATE = 5
} vmar_proto_decision_reason;

typedef struct vmar_proto_calibration_config {
    size_t struct_size;
    double score_quantile;  /* type-7 lower bound among correct calibration rows */
    double margin_quantile; /* type-7 lower bound among correct calibration rows */
    double radius_quantile; /* type-7 train-class distance upper bound */
    size_t min_correct;
    unsigned char allow_cautious;
} vmar_proto_calibration_config;

/* One stable origin ID per row. Train/calibration IDs MUST be disjoint. */
typedef struct vmar_proto_partition_view {
    size_t struct_size;
    vmar_proto_dataset_view data;
    const uint64_t *origin_ids;
} vmar_proto_partition_view;

typedef struct vmar_proto_calibration_description {
    size_t struct_size;
    size_t correct_calibration_rows;
    size_t calibration_rows;
    size_t class_count;
    double score_floor;
    double margin_floor;
    const double *class_radii; /* read-only, K entries */
    const char *schema_id;
} vmar_proto_calibration_description;

typedef struct vmar_proto_decision {
    size_t struct_size;
    uint32_t predicted_class_id;
    double best_score;
    double margin; /* NAN when K=1; margin is unavailable, never invented */
    double winning_distance;
    double winning_radius;
    vmar_proto_decision_kind kind;
    vmar_proto_decision_reason reason;
} vmar_proto_decision;

/* Returns VMAR_PROTO_ERR_STATE when correct calibration rows are insufficient.
 * No model or calibration output is created in this case. */
vmar_proto_status vmar_proto_calibrate_new(
    const vmar_proto_model *model,
    const vmar_proto_partition_view *train,
    const vmar_proto_partition_view *calibration,
    const vmar_proto_calibration_config *config,
    vmar_proto_calibration **out);

vmar_proto_status vmar_proto_calibration_describe(
    const vmar_proto_calibration *calibration,
    vmar_proto_calibration_description *out);

/* Uses exact PT-F1 prediction machinery; one row at a time. */
vmar_proto_status vmar_proto_decide(
    const vmar_proto_model *model,
    const vmar_proto_calibration *calibration,
    const vmar_proto_matrix_view *query,
    vmar_proto_decision *out);

/* Optional additive gate: retain legacy decision unless confident and outside
 * lambda * winning_radius. A veto becomes REJECT, not a new class.
 * Finite lambda > 0 required; cautious decisions remain unchanged.
 * A zero radius admits only zero distance. No mutation of model/calibration.
 */
vmar_proto_status vmar_proto_decide_geometric(
    const vmar_proto_model *model,
    const vmar_proto_calibration *calibration,
    const vmar_proto_matrix_view *query,
    double lambda,
    vmar_proto_decision *out);

void vmar_proto_calibration_destroy(vmar_proto_calibration *calibration);

#ifdef __cplusplus
}
#endif
#endif
