#include <math.h>
#include <stdio.h>

/* Variant 6: Adaptive step arc length using curvature to modulate h. */

static double fun(double x) {
    double t = x;
    double d = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        t += sin(d * x) / d;
    }
    return t;
}

static double arclen_adaptive(void) {
    double a = 0.0, b = M_PI;
    double x = a;
    double s = 0.0;
    while (x < b) {
        double h = 1e-3 + 1e-3 * fabs(sin(x)); /* crude curvature proxy */
        if (x + h > b) h = b - x;
        double f0 = fun(x);
        double f1 = fun(x + h);
        double d = f1 - f0;
        s += sqrt(h * h + d * d);
        x += h;
    }
    return s;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 2000; ++i) acc += arclen_adaptive();
    printf("%.13e\n", acc);
    return 0;
}
