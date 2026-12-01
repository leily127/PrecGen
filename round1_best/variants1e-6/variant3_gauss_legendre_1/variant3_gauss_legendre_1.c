#include <math.h>
#include <stdio.h>

/* Variant 3: Implicit Gauss-Legendre 2-stage (fixed-point). */

static double simulate(double t0, double w0, int N) {
    double h = 0.01;
    double L = 2.0;
    double g = 9.80665;
    double t = t0, w = w0;
    for (int i = 0; i < N; ++i) {
        /* Fixed-point for implicit midpoint */
        double t1 = t, w1 = w;
        for (int it = 0; it < 5; ++it) {
            double tm = 0.5 * (t + t1);
            double wm = 0.5 * (w + w1);
            t1 = t + h * wm;
            w1 = w - h * (g / L) * sin(tm);
        }
        t = t1;
        w = w1;
    }
    return t;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 20000; ++i) acc += simulate(0.0, 1.0, 1000);
    printf("%.13e\n", acc);
    return 0;
}
