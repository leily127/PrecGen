#include <math.h>
#include <stdio.h>

/* Variant 10: Choose h to balance truncation and rounding for derivative. */

static double f(double x) { return pow(x, 1.5); }

static double deriv_balanced(double x) {
    double eps = 1e-16;
    double fpp = 0.75 * pow(x, -0.5); /* second derivative of x^1.5 */
    double h = sqrt(eps * fabs(x) / fabs(fpp));
    return (f(x + h) - f(x - h)) / (2.0 * h);
}

int main(void) {
    double acc = 0.0;
    for (int i = 1; i < 500000; ++i) {
        double x = 0.1 + 0.0001 * (i % 1000);
        acc += deriv_balanced(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
