#include "fixture_pt_f2.h"
#include <stdio.h>

int main(void) {
    vmar_proto_model *m=NULL;vmar_proto_calibration *c=NULL;
    if(pt_fixture(&m,&c)!=VMAR_PROTO_OK)return 1;
    vmar_proto_calibration_description cd={.struct_size=sizeof(cd)};
    if(vmar_proto_calibration_describe(c,&cd)!=VMAR_PROTO_OK)return 2;
    const double query[][2]={{2,1},{3,1},{4.5,3},{7,5},{5,4}};
    puts("case_id,predicted_class_id,best_score,margin,winning_distance,winning_radius,score_floor,margin_floor,correct_calibration_rows,decision,reason");
    for(size_t i=0;i<sizeof(query)/sizeof(query[0]);++i) {
        vmar_proto_matrix_view q={sizeof(q),query[i],1,2,2,"xy_v1"};
        vmar_proto_decision decision={.struct_size=sizeof(decision)};
        if(vmar_proto_decide(m,c,&q,&decision)!=VMAR_PROTO_OK)return 3;
        printf("%zu,%u,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%zu,%d,%d\n",
               i+1,decision.predicted_class_id,decision.best_score,decision.margin,
               decision.winning_distance,decision.winning_radius,cd.score_floor,
               cd.margin_floor,cd.correct_calibration_rows,(int)decision.kind,(int)decision.reason);
    }
    vmar_proto_calibration_destroy(c);vmar_proto_model_destroy(m);return 0;
}
