#include "vmar_prototypes/prototypes.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct vmar_proto_model {
    size_t feature_dim, class_count, trained_samples;
    uint32_t *class_ids;
    size_t *class_counts;
    double *centroids;
    char schema_id[VMAR_PROTO_SCHEMA_MAX];
    double temperature;
};

static int mul_overflow(size_t a, size_t b, size_t *out) {
    if (a && b > SIZE_MAX / a) return 1;
    *out = a * b;
    return 0;
}

static int valid_schema(const char *s) {
    if (!s || !s[0]) return 0;
    for (size_t i = 1; i < VMAR_PROTO_SCHEMA_MAX; ++i)
        if (s[i] == '\0') return 1;
    return 0;
}

static size_t class_pos(const uint32_t *ids, size_t n, uint32_t target) {
    for (size_t k = 0; k < n; ++k) if (ids[k] == target) return k;
    return n;
}

const char *vmar_proto_status_string(vmar_proto_status s) {
    switch (s) {
    case VMAR_PROTO_OK: return "ok";
    case VMAR_PROTO_ERR_ARGUMENT: return "invalid argument";
    case VMAR_PROTO_ERR_DIMENSION: return "dimension mismatch";
    case VMAR_PROTO_ERR_CAPACITY: return "insufficient capacity";
    case VMAR_PROTO_ERR_NUMERIC: return "nonfinite numeric result";
    case VMAR_PROTO_ERR_SCHEMA: return "representation schema mismatch";
    case VMAR_PROTO_ERR_CLASS: return "unknown or duplicate class";
    case VMAR_PROTO_ERR_EMPTY_CLASS: return "class without training examples";
    case VMAR_PROTO_ERR_ALLOC: return "allocation failure";
    case VMAR_PROTO_ERR_STATE: return "invalid model state";
    default: return "unknown status";
    }
}

void vmar_proto_model_destroy(vmar_proto_model *m) {
    if (!m) return;
    free(m->class_ids);
    free(m->class_counts);
    free(m->centroids);
    free(m);
}

vmar_proto_status vmar_proto_fit_new(const vmar_proto_config *cfg,
                                    const vmar_proto_dataset_view *train,
                                    vmar_proto_model **out_model) {
    if (!out_model) return VMAR_PROTO_ERR_ARGUMENT;
    *out_model = NULL;
    if (!cfg || !train || cfg->struct_size != sizeof(*cfg) ||
        train->struct_size != sizeof(*train) || !cfg->class_ids ||
        !train->class_ids || !train->features ||
        !cfg->feature_dim || !cfg->class_count || !train->sample_count ||
        !valid_schema(cfg->schema_id) || !valid_schema(train->schema_id))
        return VMAR_PROTO_ERR_ARGUMENT;
    if (cfg->feature_dim != train->feature_dim ||
        train->row_stride < train->feature_dim)
        return VMAR_PROTO_ERR_DIMENSION;
    if (strcmp(cfg->schema_id, train->schema_id)) return VMAR_PROTO_ERR_SCHEMA;
    if (!isfinite(cfg->temperature) || cfg->temperature <= 0.0)
        return VMAR_PROTO_ERR_NUMERIC;
    size_t kd, span;
    if (mul_overflow(cfg->class_count, cfg->feature_dim, &kd) ||
        mul_overflow(kd, sizeof(double), &span) ||
        mul_overflow(cfg->class_count, sizeof(uint32_t), &span) ||
        mul_overflow(cfg->class_count, sizeof(size_t), &span) ||
        mul_overflow(train->sample_count - 1, train->row_stride, &span) ||
        span > SIZE_MAX - cfg->feature_dim)
        return VMAR_PROTO_ERR_CAPACITY;

    for (size_t k = 0; k < cfg->class_count; ++k)
        if (class_pos(cfg->class_ids, k, cfg->class_ids[k]) != k)
            return VMAR_PROTO_ERR_CLASS;

    vmar_proto_model *m = calloc(1, sizeof(*m));
    if (!m) return VMAR_PROTO_ERR_ALLOC;
    m->feature_dim = cfg->feature_dim;
    m->class_count = cfg->class_count;
    m->trained_samples = train->sample_count;
    m->temperature = cfg->temperature;
    strcpy(m->schema_id, cfg->schema_id);
    m->class_ids = malloc(m->class_count * sizeof(uint32_t));
    m->class_counts = calloc(m->class_count, sizeof(size_t));
    m->centroids = calloc(kd, sizeof(double));
    if (!m->class_ids || !m->class_counts || !m->centroids) {
        vmar_proto_model_destroy(m);
        return VMAR_PROTO_ERR_ALLOC;
    }
    memcpy(m->class_ids, cfg->class_ids, m->class_count * sizeof(uint32_t));

    for (size_t i = 0; i < train->sample_count; ++i) {
        const size_t k = class_pos(m->class_ids, m->class_count, train->class_ids[i]);
        if (k == m->class_count) {
            vmar_proto_model_destroy(m);
            return VMAR_PROTO_ERR_CLASS;
        }
        if (m->class_counts[k] == SIZE_MAX) {
            vmar_proto_model_destroy(m);
            return VMAR_PROTO_ERR_CAPACITY;
        }
        ++m->class_counts[k];
        const double *x = train->features + i * train->row_stride;
        for (size_t j = 0; j < m->feature_dim; ++j) {
            if (!isfinite(x[j])) {
                vmar_proto_model_destroy(m);
                return VMAR_PROTO_ERR_NUMERIC;
            }
            const size_t index = k * m->feature_dim + j;
            m->centroids[index] += x[j];
            if (!isfinite(m->centroids[index])) {
                vmar_proto_model_destroy(m);
                return VMAR_PROTO_ERR_NUMERIC;
            }
        }
    }
    for (size_t k = 0; k < m->class_count; ++k) {
        if (!m->class_counts[k]) {
            vmar_proto_model_destroy(m);
            return VMAR_PROTO_ERR_EMPTY_CLASS;
        }
        for (size_t j = 0; j < m->feature_dim; ++j)
            m->centroids[k * m->feature_dim + j] /= (double)m->class_counts[k];
    }
    *out_model = m;
    return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_model_describe(const vmar_proto_model *m,
                                           vmar_proto_description *out) {
    if (!m || !out || out->struct_size != sizeof(*out))
        return VMAR_PROTO_ERR_ARGUMENT;
    vmar_proto_description tmp = {
        .struct_size = sizeof(*out), .feature_dim = m->feature_dim,
        .class_count = m->class_count, .trained_samples = m->trained_samples,
        .class_ids = m->class_ids, .class_counts = m->class_counts,
        .centroids = m->centroids, .schema_id = m->schema_id,
        .temperature = m->temperature
    };
    *out = tmp;
    return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_workspace_required(const vmar_proto_model *m,
                                               size_t samples, size_t *required) {
    if (!m || !required || !samples) return VMAR_PROTO_ERR_ARGUMENT;
    size_t total;
    if (mul_overflow(samples, m->class_count, &total) ||
        mul_overflow(total, 3, &total) ||
        mul_overflow(total, sizeof(double), &(size_t){0}))
        return VMAR_PROTO_ERR_CAPACITY;
    *required = total;
    return VMAR_PROTO_OK;
}

vmar_proto_status vmar_proto_predict_batch(const vmar_proto_model *m,
                                          const vmar_proto_matrix_view *q,
                                          vmar_proto_output_view *out,
                                          double *workspace,
                                          size_t available) {
    if (!m || !q || !out || q->struct_size != sizeof(*q) ||
        out->struct_size != sizeof(*out) || !q->features || !q->sample_count ||
        !workspace || !out->distances || !out->scores ||
        !out->normalized_scores || !out->predicted_class_ids || !out->tie_flags ||
        !valid_schema(q->schema_id)) return VMAR_PROTO_ERR_ARGUMENT;
    if (q->feature_dim != m->feature_dim || q->row_stride < m->feature_dim)
        return VMAR_PROTO_ERR_DIMENSION;
    if (strcmp(q->schema_id, m->schema_id)) return VMAR_PROTO_ERR_SCHEMA;
    size_t need, cells, span;
    if (vmar_proto_workspace_required(m, q->sample_count, &need) != VMAR_PROTO_OK ||
        mul_overflow(q->sample_count, m->class_count, &cells) ||
        mul_overflow(q->sample_count - 1, q->row_stride, &span) ||
        span > SIZE_MAX - m->feature_dim)
        return VMAR_PROTO_ERR_CAPACITY;
    if (available < need || out->matrix_capacity < cells ||
        out->row_capacity < q->sample_count) return VMAR_PROTO_ERR_CAPACITY;

    double *dist = workspace, *scores = workspace + cells, *norm = workspace + 2*cells;
    for (size_t i = 0; i < q->sample_count; ++i) {
        const double *x = q->features + i * q->row_stride;
        for (size_t j = 0; j < m->feature_dim; ++j)
            if (!isfinite(x[j])) return VMAR_PROTO_ERR_NUMERIC;
        double maxscore = -INFINITY;
        for (size_t k = 0; k < m->class_count; ++k) {
            double sq = 0.0;
            const double *mu = m->centroids + k*m->feature_dim;
            for (size_t j = 0; j < m->feature_dim; ++j) {
                const double diff = x[j] - mu[j];
                if (!isfinite(diff)) return VMAR_PROTO_ERR_NUMERIC;
                sq += diff * diff;
                if (!isfinite(sq)) return VMAR_PROTO_ERR_NUMERIC;
            }
            const size_t pos = i*m->class_count + k;
            dist[pos] = sqrt(sq);
            scores[pos] = -dist[pos];
            if (scores[pos] > maxscore) maxscore = scores[pos];
        }
        double denom = 0.0;
        for (size_t k = 0; k < m->class_count; ++k) {
            const size_t pos = i*m->class_count + k;
            norm[pos] = exp((scores[pos] - maxscore) / m->temperature);
            denom += norm[pos];
        }
        if (!isfinite(denom) || denom <= 0.0) return VMAR_PROTO_ERR_NUMERIC;
        for (size_t k = 0; k < m->class_count; ++k)
            norm[i*m->class_count+k] /= denom;
    }
    /* Commit output only after all rows have succeeded. */
    memcpy(out->distances, dist, cells*sizeof(double));
    memcpy(out->scores, scores, cells*sizeof(double));
    memcpy(out->normalized_scores, norm, cells*sizeof(double));
    for (size_t i = 0; i < q->sample_count; ++i) {
        size_t best = 0;
        unsigned char tied = 0;
        for (size_t k = 1; k < m->class_count; ++k) {
            if (dist[i*m->class_count+k] < dist[i*m->class_count+best]) {
                best = k;
                tied = 0;
            } else if (dist[i*m->class_count+k] == dist[i*m->class_count+best]) {
                tied = 1;
            }
        }
        out->predicted_class_ids[i] = m->class_ids[best];
        out->tie_flags[i] = tied;
    }
    return VMAR_PROTO_OK;
}
