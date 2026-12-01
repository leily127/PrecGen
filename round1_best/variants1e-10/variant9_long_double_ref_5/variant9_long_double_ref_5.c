#include <math.h>
#include <stdio.h>

/* Variant 9: long double reference for RK4 pendulum. */

static long double simulate(long double t0, long double w0, int N) {
    long double h = 0.01L;
    long double L = 2.0L;
    long double g = 9.80665L;
    long double t = t0, w = w0;
    for (int i = 0; i < N; ++i) {
        long double k1t = w;
        long double k1w = -(g / L) * sinl(t);
        long double k2t = w + 0.5L * h * k1w;
        long double k2w = -(g / L) * sinl(t + 0.5L * h * k1t);
        long double k3t = w + 0.5L * h * k2w;
        long double k3w = -(g / L) * sinl(t + 0.5L * h * k2t);
        long double k4t = w + h * k3w;
        long double k4w = -(g / L) * sinl(t + h * k3t);
        t += (h / 6.0L) * (k1t + 2*k2t + 2*k3t + k4t);
        w += (h / 6.0L) * (k1w + 2*k2w + 2*k3w + k4w);
    }
    return t;
}

int main(void) {
    long double acc = 0.0L;
    for (int i = 0; i < 20000; ++i) acc += simulate(0.0L, 1.0L, 1000);
    printf("%.13Le\n", acc);
    return 0;
}
