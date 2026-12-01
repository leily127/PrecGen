#include <math.h>
#include <stdio.h>

/* Variant 10: long double reference for y*exp(x). */

static long double expmult_ld(long double x, long double y) {
    return y * expl(x);
}

int main(void) {
    long double acc = 0.0L;
    for (int i = 0; i < 200000; ++i) {
        long double x = -1.0L + 0.00001L * (i % 100000);
        acc += expmult_ld(x, 2.0L);
    }
    printf("%.13Le\n", acc);
    return 0;
}
