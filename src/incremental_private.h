#ifndef VMAR_INCREMENTAL_PRIVATE_H
#define VMAR_INCREMENTAL_PRIVATE_H
#include "vmar_prototypes/recalibration.h"
struct vmar_proto_incremental_state {
    size_t dim,k,n,origin_n,reserved_n,event_n;
    uint64_t revision;
    uint32_t *ids;
    size_t *counts;
    double *mu;
    uint64_t *origins,*reserved,*events;
    size_t *event_sizes;
    char schema[VMAR_PROTO_SCHEMA_MAX];
    double temperature;
    vmar_proto_incremental_calibration_state calibration_state;
};
struct vmar_proto_revision_calibration {
    uint64_t revision;
    size_t k,d,n_train,n_cal,n_correct;
    uint32_t *ids;
    size_t *counts;
    double *centroids,*radii;
    double temperature,score_floor,margin_floor;
    char schema[VMAR_PROTO_SCHEMA_MAX];
    unsigned char cautious;
    vmar_proto_calibration_config config;
    uint64_t ledger_identity;
};
uint64_t vmar_proto_internal_ledger_identity(const vmar_proto_incremental_state *s);
#endif
