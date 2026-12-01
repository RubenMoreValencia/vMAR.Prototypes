/* Imagen-independent example: feature vectors from a generic measurement.
 * No image, ML, R, Python or UI dependencies. */
#include "vmar_prototypes/prototypes.h"
#include <math.h>
#include <stdio.h>

int main(void) {
    const uint32_t classes[]={10,20};
    const double train_x[]={1,1,3,1,6,5,8,5};
    const uint32_t train_y[]={10,10,20,20};
    const vmar_proto_config config={sizeof(config),2,2,classes,"signals_v1",1.0};
    const vmar_proto_dataset_view train={sizeof(train),train_x,train_y,4,2,2,"signals_v1"};
    vmar_proto_model *model=NULL;
    if(vmar_proto_fit_new(&config,&train,&model)!=VMAR_PROTO_OK)return 1;
    const double reading[]={2.5,1.5};
    const vmar_proto_matrix_view query={sizeof(query),reading,1,2,2,"signals_v1"};
    double dist[2],score[2],norm[2],scratch[6];
    uint32_t prediction=0;unsigned char tie=0;
    vmar_proto_output_view result={sizeof(result),dist,score,norm,&prediction,&tie,2,1};
    vmar_proto_status status=vmar_proto_predict_batch(model,&query,&result,scratch,6);
    if(status!=VMAR_PROTO_OK || prediction!=10 || tie || !isfinite(norm[0])){
        vmar_proto_model_destroy(model);return 2;
    }
    printf("PT-C1 generic features PASS: class=%u score=%.17g\n",prediction,norm[0]);
    vmar_proto_model_destroy(model);return 0;
}
