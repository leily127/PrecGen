#include <math.h>
#include <stdio.h>

/* Variant 10: Finite-difference sensitivity of arc length to scaling factor on sin terms. */

static double fun_scaled(double x, double s) {
    double t = x;
    double d = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        t += s * sin(d * x) / d;
    }
    return t;
}

static double arclen_sens(double s) {
    double a = 0.0, b = M_PI;
    double h = 0.001;
    double x = a;
    double acc = 0.0;
    while (x < b) {
        double f0 = fun_scaled(x, s);
        double f1 = fun_scaled(x + h, s);
        double d = f1 - f0;
        acc += sqrt(h * h + d * d);
        x += h;
    }
    return acc;
}

static double d_arclen_ds(void) {
    double h = 1e-4;
    double f1 = arclen_sens(1.0 + h);
    double f0 = arclen_sens(1.0 - h);
    return (f1 - f0) / (2.0 * h);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 200; ++i) acc += d_arclen_ds();
    printf("%.13e\n", acc);
    return 0;
}
