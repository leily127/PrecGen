#include <math.h>
#include <stdio.h>

/* Variant 3: 5-point Gauss-Legendre for arc length integrand sqrt(1+(f')^2). */

static double funp(double x) {
    double d = 1.0;
    double s = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        s += cos(d * x);
    }
    return s;
}

static const double w[5] = {
    0.2369268850, 0.4786286705, 0.5688888889, 0.4786286705, 0.2369268850
};
static const double z[5] = {
    -0.9061798459, -0.5384693101, 0.0, 0.5384693101, 0.9061798459
};

static double arclen_gl5(void) {
    double a = 0.0, b = M_PI;
    double mid = 0.5 * (a + b);
    double half = 0.5 * (b - a);
    double s = 0.0;
    for (int i = 0; i < 5; ++i) {
        double x = mid + half * z[i];
        double fp = funp(x);
        s += w[i] * sqrt(1.0 + fp * fp);
    }
    return half * s;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 2000; ++i) acc += arclen_gl5();
    printf("%.13e\n", acc);
    return 0;
}
