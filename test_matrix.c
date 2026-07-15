#include <stdio.h>
#include <string.h>
#include "gf256.h"
#include "matrix.h"

int main() {
    gf_init();
    uint8_t V[32*20];
    matrix_build_vandermonde(V, 32, 20);
    uint8_t sub_V[20*20];
    for (int i=0; i<20; i++) {
        memcpy(sub_V + i*20, V + i*20, 20);
    }
    int res = matrix_invert(sub_V, 20);
    printf("Invert result: %d\n", res);
    
    // Check if sub_V * V(0..19) == Identity
    uint8_t id[20*20];
    uint8_t V_orig[20*20];
    for (int i=0; i<20; i++) memcpy(V_orig + i*20, V + i*20, 20);
    
    matrix_mul(sub_V, V_orig, id, 20, 20, 20);
    int ok = 1;
    for (int r=0; r<20; r++) {
        for (int c=0; c<20; c++) {
            if (id[r*20+c] != (r==c ? 1 : 0)) ok = 0;
        }
    }
    printf("Identity check: %d\n", ok);
    return 0;
}
