#include <math.h>
#include <stdio.h>

/* Variant 5: Complex frequency magnitude proxy. */

int main(void) {
    double acc = 0.0;
    for (int i = 1; i <= 200000; ++i) {
        double x = 0.001 * i;
        double re = exp(-x) * cos(0.1 * x);
        double im = exp(-x) * sin(0.1 * x);
        acc += hypot(re, im);
    }
    printf("%.13e\n", acc);
    return 0;
}
