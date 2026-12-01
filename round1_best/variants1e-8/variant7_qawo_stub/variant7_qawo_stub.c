#include <math.h>
#include <stdio.h>

/* Variant 7: Adaptive oscillatory quadrature stub. */

static double f(double x) { return exp(-x) * cos(5.0 * x); }

int main(void) {
    double acc = 0.0;
    double a = 0.0, b = 10.0;
    int n = 10000;
    double h = (b - a) / n;
    for (int k = 0; k < 100; ++k) {
        double sum = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = a + i * h;
            double w = (i == 0 || i == n) ? 0.5 : 1.0;
            sum += w * f(x);
        }
        acc += sum * h;
    }
    printf("%.13e\n", acc);
    return 0;
}
