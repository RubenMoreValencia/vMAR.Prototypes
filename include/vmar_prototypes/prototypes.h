#ifndef VMAR_PROTOTYPES_PROTOTYPES_H
#define VMAR_PROTOTYPES_PROTOTYPES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_PROTO_VERSION_MAJOR 0
#define VMAR_PROTO_VERSION_MINOR 1
#define VMAR_PROTO_VERSION_PATCH 0
#define VMAR_PROTO_SCHEMA_MAX 96

typedef enum vmar_proto_status {
    VMAR_PROTO_OK = 0,
    VMAR_PROTO_ERR_ARGUMENT = 1,
    VMAR_PROTO_ERR_DIMENSION = 2,
    VMAR_PROTO_ERR_CAPACITY = 3,
    VMAR_PROTO_ERR_NUMERIC = 4,
    VMAR_PROTO_ERR_SCHEMA = 5,
    VMAR_PROTO_ERR_CLASS = 6,
    VMAR_PROTO_ERR_EMPTY_CLASS = 7,
    VMAR_PROTO_ERR_ALLOC = 8,
    VMAR_PROTO_ERR_STATE = 9
} vmar_proto_status;

/* Immutable after a successful fit; owned by the caller. */
typedef struct vmar_proto_model vmar_proto_model;

/* Each class ID must be unique; position defines output order and tie-break. */
typedef struct vmar_proto_config {
    size_t struct_size;
    size_t feature_dim;
    size_t class_count;
    const uint32_t *class_ids;
    const char *schema_id;
    double temperature; /* 1.0 reproduces the historical R score rule. */
} vmar_proto_config;

/* row_stride counts doubles (not bytes); must be >= feature_dim. */
typedef struct vmar_proto_dataset_view {
    size_t struct_size;
    const double *features;
    const uint32_t *class_ids;
    size_t sample_count;
    size_t feature_dim;
    size_t row_stride;
    const char *schema_id;
} vmar_proto_dataset_view;

typedef struct vmar_proto_matrix_view {
    size_t struct_size;
    const double *features;
    size_t sample_count;
    size_t feature_dim;
    size_t row_stride;
    const char *schema_id;
} vmar_proto_matrix_view;

/* Each matrix is B*K row-major; label/tie arrays each have B elements. */
typedef struct vmar_proto_output_view {
    size_t struct_size;
    double *distances;
    double *scores;
    double *normalized_scores;
    uint32_t *predicted_class_ids;
    unsigned char *tie_flags;
    size_t matrix_capacity; /* number of doubles per output matrix */
    size_t row_capacity;    /* elements in each per-sample array */
} vmar_proto_output_view;

/* Read-only metadata; output pointers refer to model-owned memory. */
typedef struct vmar_proto_description {
    size_t struct_size;
    size_t feature_dim;
    size_t class_count;
    size_t trained_samples;
    const uint32_t *class_ids;
    const size_t *class_counts;
    const double *centroids; /* K*D, row-major */
    const char *schema_id;
    double temperature;
} vmar_proto_description;

const char *vmar_proto_status_string(vmar_proto_status status);

/* On failure *out_model == NULL. No external learning engine is used. */
vmar_proto_status vmar_proto_fit_new(const vmar_proto_config *cfg,
                                    const vmar_proto_dataset_view *train,
                                    vmar_proto_model **out_model);

/* No mutation; a successful call exposes a read-only view. */
vmar_proto_status vmar_proto_model_describe(const vmar_proto_model *model,
                                           vmar_proto_description *out);

/* Required scratch doubles = 3*B*K; caller owns workspace. */
vmar_proto_status vmar_proto_workspace_required(const vmar_proto_model *model,
                                               size_t sample_count,
                                               size_t *required_doubles);

/* Atomic outputs on any validation or numerical error. B=1 and K=1 supported.
 * Input, output and workspace buffers must not overlap; workspace is writable.
 * Tie: exact equal minimal distances -> first class in explicit catalog order.
 */
vmar_proto_status vmar_proto_predict_batch(const vmar_proto_model *model,
                                          const vmar_proto_matrix_view *query,
                                          vmar_proto_output_view *out,
                                          double *workspace,
                                          size_t workspace_doubles);

void vmar_proto_model_destroy(vmar_proto_model *model);

#ifdef __cplusplus
}
#endif
#endif
