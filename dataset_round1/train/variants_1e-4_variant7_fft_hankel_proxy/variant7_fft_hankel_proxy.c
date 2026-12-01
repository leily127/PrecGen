#include <math.h>
#include <stdio.h>

/* Variant 7: Proxy Hankel transform kernel accumulation for stress. */

static double kernel(double k, double r) {
    return cos(k * r) / (1.0 + r * r);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 20000; ++i) {
        double k = 0.01 * (i % 1000);
        for (int j = 0; j < 100; ++j) {
            double r = 0.001 * j;
            acc += kernel(k, r);
        }
    }
    printf("%.13e\n", acc);
    return 0;
}
