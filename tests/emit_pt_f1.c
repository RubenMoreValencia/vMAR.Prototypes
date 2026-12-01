#include "vmar_prototypes/prototypes.h"
#include <stdio.h>

int main(void) {
    const double data[]={1,1,3,1,6,5,8,5};
    const uint32_t tags[]={11,11,22,22},catalog[]={11,22};
    const vmar_proto_config cfg={sizeof(cfg),2,2,catalog,"xy_v1",1.0};
    const vmar_proto_dataset_view train={sizeof(train),data,tags,4,2,2,"xy_v1"};
    vmar_proto_model *m=NULL;
    if (vmar_proto_fit_new(&cfg,&train,&m)!=VMAR_PROTO_OK) return 1;
    const double x[]={2.5,1.5};
    const vmar_proto_matrix_view query={sizeof(query),x,1,2,2,"xy_v1"};
    double d[2],s[2],q[2],work[6]; uint32_t pred[1]; unsigned char tie[1];
    vmar_proto_output_view out={sizeof(out),d,s,q,pred,tie,2,1};
    if (vmar_proto_predict_batch(m,&query,&out,work,6)!=VMAR_PROTO_OK) return 2;
    vmar_proto_description desc={.struct_size=sizeof(desc)};
    if (vmar_proto_model_describe(m,&desc)!=VMAR_PROTO_OK) return 3;
    puts("class_id,n,mu_1,mu_2,distance,score,normalized_score,predicted_class_id,tie");
    for (size_t k=0; k<2; ++k)
        printf("%u,%zu,%.17g,%.17g,%.17g,%.17g,%.17g,%u,%u\n",
               desc.class_ids[k],desc.class_counts[k],desc.centroids[2*k],
               desc.centroids[2*k+1],d[k],s[k],q[k],pred[0],(unsigned)tie[0]);
    vmar_proto_model_destroy(m);
    return 0;
}
