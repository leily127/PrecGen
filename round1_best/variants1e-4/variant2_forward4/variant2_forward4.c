#include <math.h>
#include <stdio.h>

/* Variant 2: 4-point forward difference derivative. */

static double f(double x) { return pow(x, 1.5); }

static double deriv_forward4(double x, double h) {
    double f1 = f(x + h/4.0);
    double f2 = f(x + h/2.0);
    double f3 = f(x + 3.0*h/4.0);
    double f4 = f(x + h);
    return ( -3.0*f1 - 10.0*f2 + 18.0*f3 - 5.0*f4 ) / (12.0 * (h/4.0));
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 500000; ++i) {
        double x = 1.0 + 0.0001 * (i % 1000);
        acc += deriv_forward4(x, 1e-3);
    }
    printf("%.13e\n", acc);
    return 0;
}
