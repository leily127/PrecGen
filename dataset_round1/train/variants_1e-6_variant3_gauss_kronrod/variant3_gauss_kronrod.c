#include <math.h>
#include <stdio.h>

/* Variant 3: Gauss-Kronrod 7-15 (approx) for exp(-x^2) on [0,1]. */

static const double xg[7] = {0.0, -0.405845, 0.405845, -0.741531, 0.741531, -0.949108, 0.949108};
static const double wg[7] = {0.417959, 0.381830, 0.381830, 0.279705, 0.279705, 0.129485, 0.129485};

static double f(double x) { return exp(-x*x); }

int main(void) {
    double acc = 0.0;
    for (int k = 0; k < 10000; ++k) {
        double sum = 0.0;
        for (int i = 0; i < 7; ++i) sum += wg[i] * f(0.5 * (xg[i] + 1.0));
        acc += 0.5 * sum;
    }
    printf("%.13e\n", acc);
    return 0;
}
