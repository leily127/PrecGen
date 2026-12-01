#include <math.h>
#include <stdio.h>

/* Variant 6: Romberg integration of integrand t^2 / ((t+x)^(1/2)(t+y)^(1/2)(t+z)^(3/2)). */

static double integrand(double t, double x, double y, double z) {
    double denom = sqrt(t + x) * sqrt(t + y) * pow(t + z, 1.5);
    return t * t / denom;
}

static double romberg_rd(double x, double y, double z) {
    double h = 1.0;
    double R[5][5] = {{0}};
    R[0][0] = 0.5 * h * (integrand(0.0, x, y, z) + integrand(1.0, x, y, z));
    for (int i = 1; i < 5; ++i) {
        h *= 0.5;
        double sum = 0.0;
        int m = 1 << (i - 1);
        for (int k = 1; k <= m; ++k) {
            sum += integrand((k - 0.5) * 2.0 * h, x, y, z);
        }
        R[i][0] = 0.5 * R[i-1][0] + h * sum;
        for (int j = 1; j <= i; ++j) {
            double p4 = pow(4.0, j);
            R[i][j] = R[i][j-1] + (R[i][j-1] - R[i-1][j-1]) / (p4 - 1.0);
        }
    }
    return R[4][4];
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 20000; ++i) {
        acc += romberg_rd(0.1, 0.2, 0.3);
    }
    printf("%.13e\n", acc);
    return 0;
}
