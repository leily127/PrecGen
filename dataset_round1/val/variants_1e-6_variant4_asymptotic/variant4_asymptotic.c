#include <math.h>
#include <stdio.h>

/* Variant 4: Asymptotic approximation for large n Laguerre at fixed x. */

static double laguerre_asymp(int n, double a, double x) {
    double t = 2.0 * sqrt(n * x);
    double val = exp(x / 2.0) * pow(x, -a / 2.0 - 0.25) * cos(t - a * M_PI / 2.0 - M_PI / 4.0) / sqrt(M_PI);
    return val;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 400000; ++i) {
        acc += laguerre_asymp(20, 0.5, 1.2);
    }
    printf("%.13e\n", acc);
    return 0;
}
