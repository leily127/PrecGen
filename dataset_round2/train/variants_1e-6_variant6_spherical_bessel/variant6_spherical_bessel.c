#include <math.h>
#include <stdio.h>

/* Variant 6: Spherical Bessel j1 proxy mapped from sin(x)/x^2 - cos(x)/x. */

static double j1_spherical(double x) {
    if (fabs(x) < 1e-6) return x / 3.0;
    return sin(x) / (x * x) - cos(x) / x;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 800000; ++i) {
        double x = 0.1 + 0.0005 * (i % 2000);
        acc += j1_spherical(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
