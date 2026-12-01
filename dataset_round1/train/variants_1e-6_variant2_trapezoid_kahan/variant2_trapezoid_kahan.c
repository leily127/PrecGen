#include <math.h>
#include <stdio.h>

/* Variant 2: Trapezoid rule with Kahan compensation for arc length. */

static double fun(double x) {
    double t = x;
    double d = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        t += sin(d * x) / d;
    }
    return t;
}

static double arclen_trap(int n) {
    double a = 0.0, b = M_PI;
    double h = (b - a) / n;
    double sum = 0.0, c = 0.0;
    for (int i = 0; i <= n; ++i) {
        double x = a + i * h;
        double fx = fun(x);
        double fxh = fun(x + h);
        double d = fxh - fx;
        double term = sqrt(h * h + d * d);
        double w = (i == 0 || i == n) ? 0.5 : 1.0;
        double y = w * term - c;
        double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    return sum * h;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 2000; ++i) {
        acc += arclen_trap(2000);
    }
    printf("%.13e\n", acc);
    return 0;
}
