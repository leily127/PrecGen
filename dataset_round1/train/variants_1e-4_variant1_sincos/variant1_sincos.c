#include <math.h>
#include <stdio.h>

/* Variant 1: Use standard sin/cos instead of Taylor. */

double ex0(double sr, double sl) {
    double inv_l = 0.1;
    double c = 12.34;
    double x = 0.0, y = 0.0;
    double theta = -0.985;
    for (int i = 0; i < 1000; ++i) {
        double dl = c * sl;
        double dr = c * sr;
        double d = 0.5 * (dl + dr);
        double dtheta = (dr - dl) * inv_l;
        double arg = theta + 0.5 * dtheta;
        x += d * cos(arg);
        y += d * sin(arg);
        theta += dtheta;
    }
    return x + 0.1 * y;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 10000; ++i) {
        acc += ex0(1.0, 0.8);
    }
    printf("%.13e\n", acc);
    return 0;
}
