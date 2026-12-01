#include <math.h>
#include <stdio.h>

/* Variant 3: SE(2) exponential map integration. */

double ex0(double sr, double sl) {
    double inv_l = 0.1;
    double c = 12.34;
    double x = 0.0, y = 0.0, theta = -0.985;
    for (int i = 0; i < 1000; ++i) {
        double dl = c * sl;
        double dr = c * sr;
        double d = 0.5 * (dl + dr);
        double dtheta = (dr - dl) * inv_l;
        double s = (fabs(dtheta) < 1e-8) ? 1.0 : sin(dtheta) / dtheta;
        double cth = (fabs(dtheta) < 1e-8) ? 0.5 * dtheta : (1.0 - cos(dtheta)) / dtheta;
        double dx = d * (s * cos(theta) - cth * sin(theta));
        double dy = d * (s * sin(theta) + cth * cos(theta));
        x += dx;
        y += dy;
        theta += dtheta;
    }
    return x + 0.1 * y;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 10000; ++i) acc += ex0(1.0, 0.8);
    printf("%.13e\n", acc);
    return 0;
}
