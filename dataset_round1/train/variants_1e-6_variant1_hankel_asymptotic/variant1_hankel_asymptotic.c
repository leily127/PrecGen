#include <math.h>
#include <stdio.h>

/* Variant 1: Hankel asymptotic for J1(x) for large x. */

static double j1_hankel(double x) {
    if (x < 1e-3) return 0.5 * x; /* small-x fallback */
    double phi = x - 3.0 * M_PI / 4.0;
    double amp = sqrt(2.0 / (M_PI * x));
    return amp * cos(phi);
}

int main(void) {
    double acc = 0.0;
    for (int i = 1; i <= 2000000; ++i) {
        double x = 10.0 + 0.0001 * (i % 10000);
        acc += j1_hankel(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
