#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 4: Sampled noisy voltage input, discrete update. */

static double randn(void) {
    double u1 = rand() / (double)RAND_MAX;
    double u2 = rand() / (double)RAND_MAX;
    return sqrt(-2.0 * log(u1 + 1e-12)) * cos(2.0 * M_PI * u2);
}

static double step_current(double i, double v, double R, double L, double dt) {
    double di = (v - R * i) / L;
    return i + dt * di;
}

int main(void) {
    srand(123);
    double i = 0.0;
    double acc = 0.0;
    double dt = 1e-3;
    for (int n = 0; n < 100000; ++n) {
        double v = 220.0 + 1.0 * randn();
        i = step_current(i, v, 10.0, 0.1, dt);
        acc += i;
    }
    printf("%.13e\n", acc);
    return 0;
}
