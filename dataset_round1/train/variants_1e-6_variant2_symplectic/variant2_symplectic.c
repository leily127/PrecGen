#include <math.h>
#include <stdio.h>

/* Variant 2: Symplectic Euler/Verlet step for pendulum. */

static double simulate(double t0, double w0, int N) {
    double h = 0.01;
    double L = 2.0;
    double g = 9.80665;
    double t = t0, w = w0;
    for (int i = 0; i < N; ++i) {
        w += h * (-(g / L) * sin(t));
        t += h * w;
    }
    return t;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 50000; ++i) acc += simulate(0.0, 1.0, 1000);
    printf("%.13e\n", acc);
    return 0;
}
