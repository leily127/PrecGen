#include <math.h>
#include <stdio.h>

/* Variant 5: Romberg on sqrt(1+(f')^2). */

static double funp(double x) {
    double d = 1.0;
    double s = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        s += cos(d * x);
    }
    return s;
}

static double integrand(double x) {
    double fp = funp(x);
    return sqrt(1.0 + fp * fp);
}

static double romberg(void) {
    double h = M_PI;
    double R[5][5] = {{0}};
    R[0][0] = 0.5 * h * (integrand(0.0) + integrand(M_PI));
    for (int i = 1; i < 5; ++i) {
        h *= 0.5;
        double sum = 0.0;
        int m = 1 << (i - 1);
        for (int k = 1; k <= m; ++k) {
            sum += integrand((k - 0.5) * 2.0 * h);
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
    for (int i = 0; i < 2000; ++i) acc += romberg();
    printf("%.13e\n", acc);
    return 0;
}
