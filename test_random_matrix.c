#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "gf256.h"
#include "matrix.h"

int main() {
    gf_init();
    uint8_t V[32*20];
    matrix_build_vandermonde(V, 32, 20);
    
    srand(time(NULL));
    int iters = 1000;
    int fails = 0;
    
    for (int it = 0; it < iters; it++) {
        uint8_t sub_V[20*20];
        int selected[32] = {0};
        int count = 0;
        while (count < 20) {
            int r = rand() % 32;
            if (!selected[r]) {
                selected[r] = 1;
                memcpy(sub_V + count*20, V + r*20, 20);
                count++;
            }
        }
        
        uint8_t copy_sub[20*20];
        memcpy(copy_sub, sub_V, 20*20);
        
        if (matrix_invert(sub_V, 20) != 0) {
            fails++;
        } else {
            uint8_t id[20*20];
            matrix_mul(sub_V, copy_sub, id, 20, 20, 20);
            for (int r=0; r<20; r++) {
                for (int c=0; c<20; c++) {
                    if (id[r*20+c] != (r==c ? 1 : 0)) {
                        fails++;
                        goto done;
                    }
                }
            }
            done:;
        }
    }
    printf("Fails: %d\n", fails);
    return 0;
}
