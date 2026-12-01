#include <math.h>
#include <stdio.h>

/* Variant 5: Damped-driven Duffing-like pendulum. */

static double simulate(double t0, double w0, int N) {
    double h = 0.01;
    double L = 2.0;
    double g = 9.80665;
    double gamma = 0.05;
    double F = 0.2;
    double omega = 1.2;
    double t = t0, w = w0;
    for (int i = 0; i < N; ++i) {
        double k1t = w;
        double k1w = -(g / L) * sin(t) - gamma * w + F * cos(omega * i * h);
        double t1 = t + h * k1t;
        double w1 = w + h * k1w;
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
