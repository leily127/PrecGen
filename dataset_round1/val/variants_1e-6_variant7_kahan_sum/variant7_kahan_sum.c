#include <math.h>
#include <stdio.h>

/* Variant 7: Kahan compensated sum over multiple h to reduce rounding. */

static double f(double x) { return pow(x, 1.5); }

static double deriv_multi(double x) {
    double hs[] = {1e-2, 5e-3, 1e-3, 5e-4};
    double sum = 0.0, c = 0.0;
    for (int i = 0; i < 4; ++i) {
        double h = hs[i];
        double d = (f(x + h) - f(x - h)) / (2.0 * h);
        double y = d - c;
        double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    return sum / 4.0;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 300000; ++i) {
        double x = 0.2 + 0.0002 * (i % 1000);
        acc += deriv_multi(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
