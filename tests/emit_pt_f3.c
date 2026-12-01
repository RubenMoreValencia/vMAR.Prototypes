#include "fixture_pt_f3.h"
#include <stdio.h>

int main(void) {
    vmar_proto_model *m=NULL;
    vmar_proto_incremental_state *s0=NULL,*s1=NULL,*s2=NULL;
    if(f3_fixture(&m,&s0,&s1,&s2)!=VMAR_PROTO_OK)return 1;
    const vmar_proto_incremental_state *states[]={s0,s1,s2};
    puts("step,class_id,n,mu_1,mu_2,query_id,distance,score,normalized_score,predicted_class_id,tie,revision,calibration_state");
    for(size_t step=0;step<3;++step) {
        vmar_proto_incremental_description d={.struct_size=sizeof(d)};
        if(vmar_proto_incremental_describe(states[step],&d)!=VMAR_PROTO_OK)return 2;
        vmar_proto_matrix_view q={sizeof(q),f3_queries,3,2,2,"xy_v1"};
        double dist[6],score[6],prob[6],work[18];
        uint32_t pred[3];unsigned char tie[3];
        vmar_proto_output_view o={sizeof(o),dist,score,prob,pred,tie,6,3};
        if(vmar_proto_incremental_predict_batch(states[step],&q,&o,work,18)!=VMAR_PROTO_OK)return 3;
        for(size_t i=0;i<3;++i)for(size_t k=0;k<2;++k){
            size_t p=i*2+k;
            printf("%zu,%u,%zu,%.17g,%.17g,%zu,%.17g,%.17g,%.17g,%u,%u,%llu,%d\n",
                step,d.class_ids[k],d.class_counts[k],d.centroids[2*k],d.centroids[2*k+1],
                i+1,dist[p],score[p],prob[p],pred[i],(unsigned)tie[i],
                (unsigned long long)d.revision,(int)d.calibration_state);
        }
    }
    f3_destroy(m,s0,s1,s2);
    return 0;
}
