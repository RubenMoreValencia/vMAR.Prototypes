#ifndef VMAR_PERSISTENCE_PRIVATE_H
#define VMAR_PERSISTENCE_PRIVATE_H
#include "vmar_prototypes/calibration.h"
struct vmar_proto_model {
    size_t feature_dim, class_count, trained_samples;
    uint32_t *class_ids;
    size_t *class_counts;
    double *centroids;
    char schema_id[VMAR_PROTO_SCHEMA_MAX];
    double temperature;
};
struct vmar_proto_calibration {
    size_t class_count, correct, total;
    double score_floor, margin_floor;
    double *radii;
    uint32_t *class_ids;
    char schema_id[VMAR_PROTO_SCHEMA_MAX + 1];
    unsigned char cautious;
    uint64_t model_identity;
    vmar_proto_calibration_config config;
};
uint64_t vmar_proto_internal_model_identity(const vmar_proto_model *model);
#endif
