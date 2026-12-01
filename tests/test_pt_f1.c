#include "vmar_prototypes/prototypes.h"

#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int tested = 0;
#define CHECK(expr) do { ++tested; if (!(expr)) { \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; \
} } while (0)
static int near(double a, double b, double tol) { return fabs(a-b) <= tol; }

static int test_main_contract(void) {
    const double xy[] = {1,1, 3,1, 6,5, 8,5};
    const uint32_t ids[] = {11,11,22,22};
    const uint32_t order[] = {11,22};
    const vmar_proto_config cfg = {sizeof(cfg),2,2,order,"xy_v1",1.0};
    const vmar_proto_dataset_view train = {sizeof(train),xy,ids,4,2,2,"xy_v1"};
    vmar_proto_model *m = NULL;
    CHECK(vmar_proto_fit_new(&cfg,&train,&m) == VMAR_PROTO_OK);
    CHECK(m != NULL);
    vmar_proto_description desc = {.struct_size=sizeof(desc)};
    CHECK(vmar_proto_model_describe(m,&desc) == VMAR_PROTO_OK);
    CHECK(desc.trained_samples == 4 && desc.class_count == 2);
    CHECK(near(desc.centroids[0],2,1e-14) && near(desc.centroids[1],1,1e-14));
    CHECK(near(desc.centroids[2],7,1e-14) && near(desc.centroids[3],5,1e-14));
    CHECK(desc.class_counts[0] == 2 && desc.class_counts[1] == 2);

    const double x[] = {2.5,1.5, 4.5,3.0}; /* second point exact tie */
    const vmar_proto_matrix_view query={sizeof(query),x,2,2,2,"xy_v1"};
    double d[4]={0},s[4]={0},q[4]={0},scratch[12];
    uint32_t predicted[2]={0}; unsigned char tied[2]={0};
    vmar_proto_output_view out={sizeof(out),d,s,q,predicted,tied,4,2};
    size_t work=0;
    CHECK(vmar_proto_workspace_required(m,2,&work) == VMAR_PROTO_OK && work==12);
    CHECK(vmar_proto_predict_batch(m,&query,&out,scratch,12) == VMAR_PROTO_OK);
    CHECK(near(d[0],sqrt(.5),1e-12) && near(d[1],sqrt(32.5),1e-12));
    CHECK(near(s[0],-sqrt(.5),1e-12));
    CHECK(near(q[0],1.0/(1.0+exp(-(sqrt(32.5)-sqrt(.5)))),1e-12));
    CHECK(near(q[0]+q[1],1.0,1e-14));
    CHECK(predicted[0]==11 && tied[0]==0);
    CHECK(predicted[1]==11 && tied[1]==1);

    const double x1[]={2.5,1.5};
    const vmar_proto_matrix_view single={sizeof(single),x1,1,2,2,"xy_v1"};
    double d1[2],s1[2],q1[2],ws1[6]; uint32_t id1[1]; unsigned char tie1[1];
    vmar_proto_output_view o1={sizeof(o1),d1,s1,q1,id1,tie1,2,1};
    CHECK(vmar_proto_predict_batch(m,&single,&o1,ws1,6)==VMAR_PROTO_OK);
    CHECK(id1[0]==11 && near(d1[0],d[0],1e-14));

    /* Failed calls must leave the complete caller output unchanged. */
    double bad[]={2.5,1.5, NAN,1.5};
    vmar_proto_matrix_view qb={sizeof(qb),bad,2,2,2,"xy_v1"};
    double old=d[0];
    CHECK(vmar_proto_predict_batch(m,&qb,&out,scratch,12)==VMAR_PROTO_ERR_NUMERIC);
    CHECK(d[0]==old && predicted[0]==11);
    CHECK(vmar_proto_predict_batch(m,&query,&out,scratch,11)==VMAR_PROTO_ERR_CAPACITY);
    qb=query; qb.schema_id="wrong_v1";
    CHECK(vmar_proto_predict_batch(m,&qb,&out,scratch,12)==VMAR_PROTO_ERR_SCHEMA);
    qb=query; qb.feature_dim=1;
    CHECK(vmar_proto_predict_batch(m,&qb,&out,scratch,12)==VMAR_PROTO_ERR_DIMENSION);
    vmar_proto_model_destroy(m);
    return 0;
}

static int test_fit_errors(void) {
    const uint32_t order[]={11,22}, tags[]={11,11};
    const double x[]={1,2,3,4};
    vmar_proto_config cfg={sizeof(cfg),2,2,order,"xy_v1",1};
    vmar_proto_dataset_view view={sizeof(view),x,tags,2,2,2,"xy_v1"};
    vmar_proto_model *m=(vmar_proto_model*)(uintptr_t)0x1;
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_EMPTY_CLASS && m==NULL);
    uint32_t duplicate[]={11,11}; cfg.class_ids=duplicate;
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_CLASS && m==NULL);
    cfg.class_ids=order; view.schema_id="different";
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_SCHEMA);
    view.schema_id="xy_v1"; view.row_stride=1;
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_DIMENSION);
    view.row_stride=2; view.sample_count=SIZE_MAX;
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_CAPACITY);
    view.sample_count=2; cfg.temperature=0;
    CHECK(vmar_proto_fit_new(&cfg,&view,&m)==VMAR_PROTO_ERR_NUMERIC);
    return 0;
}

static int test_single_class(void) {
    const uint32_t order[]={8}, labels[]={8,8};
    const double data[]={2,2, 4,4};
    const vmar_proto_config cfg={sizeof(cfg),2,1,order,"one_v1",1};
    const vmar_proto_dataset_view train={sizeof(train),data,labels,2,2,2,"one_v1"};
    vmar_proto_model *m=NULL;
    CHECK(vmar_proto_fit_new(&cfg,&train,&m)==VMAR_PROTO_OK);
    double d[1],s[1],q[1],scratch[3]; uint32_t prediction[1]; unsigned char ties[1];
    const double x[]={3,3};
    const vmar_proto_matrix_view query={sizeof(query),x,1,2,2,"one_v1"};
    vmar_proto_output_view out={sizeof(out),d,s,q,prediction,ties,1,1};
    CHECK(vmar_proto_predict_batch(m,&query,&out,scratch,3)==VMAR_PROTO_OK);
    CHECK(prediction[0]==8 && d[0]==0 && q[0]==1 && ties[0]==0);
    vmar_proto_model_destroy(m);
    return 0;
}

int main(void) {
    if (test_main_contract() || test_fit_errors() || test_single_class()) return 1;
    printf("PT-F1 C23 contract tests PASS: assertions=%d\n",tested);
    return 0;
}
