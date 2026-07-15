#include <stdio.h>
#include <time.h>
#include "gf256.h"
#include "matrix.h"

int main() {
    gf_init();
    uint8_t V[32*20];
    matrix_build_vandermonde(V, 32, 20);
    uint8_t sub_V[20*20];
    for (int i=0; i<20; i++) sub_V[i] = V[i];
    
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    for (int i=0; i<1000; i++) {
        uint8_t copy[20*20];
        for (int j=0; j<400; j++) copy[j] = V[j];
        matrix_invert(copy, 20);
    }
    clock_gettime(CLOCK_MONOTONIC, &t2);
    double ms = (t2.tv_sec - t1.tv_sec)*1000.0 + (t2.tv_nsec - t1.tv_nsec)/1e6;
    printf("1000 inverts took %f ms\n", ms);
    return 0;
}
