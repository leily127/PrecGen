#include <math.h>
#include <stdio.h>

/* Variant 1: AGM-based Carlson RD using classic iteration (toy). */

static double ellint_rd_agm(double x, double y, double z) {
    double an = (x + y + 3.0 * z) / 5.0;
    double xn = x, yn = y, zn = z;
    for (int iter = 0; iter < 10; ++iter) {
        double sqrtx = sqrt(xn);
        double sqrty = sqrt(yn);
        double sqrtz = sqrt(zn);
        double lam = sqrtx * (sqrty + sqrtz) + sqrty * sqrtz;
        an = (an + lam) * 0.25;
        xn = 0.25 * (xn + lam);
        yn = 0.25 * (yn + lam);
        zn = 0.25 * (zn + lam);
    }
    return pow(an, -1.5);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        acc += ellint_rd_agm(0.1, 0.2, 0.3);
    }
    printf("%.13e\n", acc);
    return 0;
}
