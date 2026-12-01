#include "fixture_pt_f3_f2.h"
#include <stdio.h>

int main(void) {
    vmar_proto_model *m=NULL;
    vmar_proto_incremental_state *s0=NULL,*s1=NULL,*s2=NULL;
    if(f3_fixture(&m,&s0,&s1,&s2)!=VMAR_PROTO_OK)return 1;
    vmar_proto_revision_calibration *c1=NULL,*c2=NULL;
    if(f32_calibrate(s1,1,&c1)!=VMAR_PROTO_OK ||
       f32_calibrate(s2,2,&c2)!=VMAR_PROTO_OK)return 2;
    const vmar_proto_incremental_state *states[]={s1,s2};
    const vmar_proto_revision_calibration *cals[]={c1,c2};
    puts("revision,case_id,predicted_class_id,best_score,margin,winning_distance,winning_radius,score_floor,margin_floor,correct_calibration_rows,decision,reason,calibration_revision");
    for(size_t step=0;step<2;++step) {
        vmar_proto_revision_calibration_description d={.struct_size=sizeof(d)};
        if(vmar_proto_revision_calibration_describe(cals[step],&d)!=VMAR_PROTO_OK)return 3;
        for(size_t i=0;i<5;++i) {
            vmar_proto_matrix_view q={sizeof(q),f32_queries+2*i,1,2,2,"xy_v1"};
            vmar_proto_decision dec={.struct_size=sizeof(dec)};
            if(vmar_proto_incremental_decide_calibrated(states[step],cals[step],&q,&dec)!=VMAR_PROTO_OK)return 4;
            printf("%llu,%zu,%u,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%zu,%d,%d,%llu\n",
                (unsigned long long)d.bound_revision,i+1,dec.predicted_class_id,
                dec.best_score,dec.margin,dec.winning_distance,dec.winning_radius,
                d.score_floor,d.margin_floor,d.correct_calibration_rows,
                (int)dec.kind,(int)dec.reason,(unsigned long long)d.bound_revision);
        }
    }
    vmar_proto_revision_calibration_destroy(c1);
    vmar_proto_revision_calibration_destroy(c2);
    f3_destroy(m,s0,s1,s2);return 0;
}
