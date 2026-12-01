#include <math.h>
#include <stdio.h>

/* Variant 1: Simpson integration of arc length of fun(x)=x+sum sin(2^k x)/2^k. */

static double fun(double x) {
    double t = x;
    double d = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        t += sin(d * x) / d;
    }
    return t;
}

static double arclen(double a, double b, int n) {
    double h = (b - a) / n;
    double s = 0.0;
    for (int i = 0; i <= n; ++i) {
        double x = a + i * h;
        double fx = fun(x);
        double fxh = fun(x + h);
        double d = fxh - fx;
        double term = sqrt(h * h + d * d);
        s += (i == 0 || i == n) ? term : (i % 2 ? 4.0 * term : 2.0 * term);
    }
    return s * h / 3.0;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 1000; ++i) {
        acc += arclen(0.0, M_PI, 1000);
    }
    printf("%.13e\n", acc);
    return 0;
}
