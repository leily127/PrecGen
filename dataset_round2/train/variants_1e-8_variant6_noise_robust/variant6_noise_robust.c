#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 6: Add Gaussian-like noise to inputs to stress robustness. */

static double hartmann3(double x1, double x2, double x3) {
    double e1 = (3.0 * (x1 - 0.3689) * (x1 - 0.3689)) + (10.0 * (x2 - 0.117) * (x2 - 0.117)) + (30.0 * (x3 - 0.2673) * (x3 - 0.2673));
    double e2 = (0.1 * (x1 - 0.4699) * (x1 - 0.4699)) + (10.0 * (x2 - 0.4387) * (x2 - 0.4387)) + (35.0 * (x3 - 0.747) * (x3 - 0.747));
    double e3 = (3.0 * (x1 - 0.1091) * (x1 - 0.1091)) + (10.0 * (x2 - 0.8732) * (x2 - 0.8732)) + (30.0 * (x3 - 0.5547) * (x3 - 0.5547));
    double e4 = (0.1 * (x1 - 0.03815) * (x1 - 0.03815)) + (10.0 * (x2 - 0.5743) * (x2 - 0.5743)) + (35.0 * (x3 - 0.8828) * (x3 - 0.8828));
    return -(1.0 * exp(-e1) + 1.2 * exp(-e2) + 3.0 * exp(-e3) + 3.2 * exp(-e4));
}

static double randn(void) {
    double u1 = rand() / (double)RAND_MAX;
    double u2 = rand() / (double)RAND_MAX;
    return sqrt(-2.0 * log(u1 + 1e-12)) * cos(2.0 * M_PI * u2);
}

int main(void) {
    srand(7);
    double acc = 0.0;
    for (int i = 0; i < 500000; ++i) {
        double x1 = 0.5 + 0.01 * randn();
        double x2 = 0.7 + 0.01 * randn();
        double x3 = 0.9 + 0.01 * randn();
        acc += hartmann3(x1, x2, x3);
    }
    printf("%.13e\n", acc);
    return 0;
}
