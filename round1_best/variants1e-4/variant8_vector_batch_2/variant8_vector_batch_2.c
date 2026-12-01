#include <math.h>
#include <stdio.h>

/* Variant 8: Batch arc segment accumulation to mimic SIMD workload. */

static double fun(double x) {
    double t = x;
    double d = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        t += sin(d * x) / d;
    }
    return t;
}

int main(void) {
    double xs[4] = {0.0, 0.5, 1.0, 1.5};
    double h = 0.01;
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) {
        for (int j = 0; j < 4; ++j) {
            double x = xs[j];
            double d = fun(x + h) - fun(x);
            acc += sqrt(h * h + d * d);
        }
    }
    printf("%.13e\n", acc);
    return 0;
}
