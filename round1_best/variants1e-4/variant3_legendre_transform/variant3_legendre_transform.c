#include <math.h>
#include <stdio.h>

/* Variant 3: Use Legendre E and F approximation to emulate RD-related workload. */

static double legendre_F(double phi, double k) {
    double m = k * k;
    double s = sin(phi);
    double c = cos(phi);
    double denom = sqrt(1.0 - m * s * s);
    return atan2(s * sqrt(1.0 - m), c * denom);
}

static double legendre_E(double phi, double k) {
    double m = k * k;
    double s = sin(phi);
    double c = cos(phi);
    double denom = sqrt(1.0 - m * s * s);
    return atan2((1.0 - m) * s, c * denom);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 300000; ++i) {
        double phi = 0.1 + 0.0001 * (i % 1000);
        double k = 0.5;
        acc += legendre_F(phi, k) + legendre_E(phi, k);
    }
    printf("%.13e\n", acc);
    return 0;
}
