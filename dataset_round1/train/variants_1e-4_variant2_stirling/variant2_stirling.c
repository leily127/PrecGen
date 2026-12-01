#include <math.h>
#include <stdio.h>

/* Variant 2: Stirling approximation for pochhammer. */

static double stirling_loggamma(double z) {
    return (z - 0.5) * log(z) - z + 0.5 * log(2.0 * M_PI);
}

static double poch_stirling(double a, double x) {
    double lg = stirling_loggamma(a + x) - stirling_loggamma(a);
    return exp(lg);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) {
        acc += poch_stirling(10.0, 0.5 + 1e-3 * (i % 1000));
    }
    printf("%.13e\n", acc);
    return 0;
}
