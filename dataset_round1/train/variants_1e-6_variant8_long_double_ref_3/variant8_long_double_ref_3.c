#include <math.h>
#include <stdio.h>

/* Variant 8: long double Newton reference. */

int main(void) {
    long double x = 2.0L;
    long double acc = 0.0L;
    for (int i = 0; i < 50000; ++i) {
        long double fx = x*x*x - 2.0L*x - 5.0L;
        long double fpx = 3.0L*x*x - 2.0L;
        x -= fx / fpx;
        acc += x;
    }
    printf("%.13Le\n", acc);
    return 0;
}
