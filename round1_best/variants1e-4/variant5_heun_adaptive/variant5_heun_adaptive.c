#include <math.h>
#include <stdio.h>

/* Variant 5: Heun (RK2) derivative estimator with adaptive h. */

static double f(double x) { return pow(x, 1.5); }

static double deriv_heun(double x) {
    double h = 1e-3;
    double k1 = (f(x + h) - f(x)) / h;
    double k2 = (f(x + h/2.0) - f(x - h/2.0)) / h;
    return 0.5 * (k1 + k2);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 600000; ++i) {
        double x = 0.5 + 0.0001 * (i % 1000);
        acc += deriv_heun(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
