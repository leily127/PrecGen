#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 3: Lead-lag with noise in measurement. */

static double randn(void) {
    double u1 = rand() / (double)RAND_MAX;
    double u2 = rand() / (double)RAND_MAX;
    return sqrt(-2.0 * log(u1 + 1e-12)) * cos(2.0 * M_PI * u2);
}

static double simulate(double y, double yd) {
    double eps = 0.01;
    double Ac00 = 0.499;
    double Ac01 = -0.05;
    double Ac10 = 0.01;
    double Ac11 = 1.0;
    double Bc0 = 1.0;
    double Cc0 = 564.48;
    double xc0 = 0.0, xc1 = 0.0;
    double e = 1.0;
    while (e > eps) {
        double v = y - yd + 0.1 * randn();
        double yc = fmax(-1.0, fmin(1.0, v));
        xc0 = (Ac00 * xc0) + ((Ac01 * xc1) + (Bc0 * yc));
        xc1 = (Ac10 * xc0) + ((Ac11 * xc1));
        e = fabs((yc - xc1));
    }
    double yc_out = Cc0 * xc0;
    return yc_out;
}

int main(void) {
    srand(999);
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) acc += simulate(50.0, 60.0);
    printf("%.13e\n", acc);
    return 0;
}
