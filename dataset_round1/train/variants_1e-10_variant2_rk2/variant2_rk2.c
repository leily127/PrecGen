#include <math.h>
#include <stdio.h>

/* Variant 2: RK2 integration of pose. */

double ex0(double sr, double sl) {
    double inv_l = 0.1;
    double c = 12.34;
    double x = 0.0, y = 0.0, theta = -0.985;
    for (int i = 0; i < 1000; ++i) {
        double dl = c * sl;
        double dr = c * sr;
        double d = 0.5 * (dl + dr);
        double dtheta = (dr - dl) * inv_l;
        double k1x = d * cos(theta);
        double k1y = d * sin(theta);
        double k2x = d * cos(theta + 0.5 * dtheta);
        double k2y = d * sin(theta + 0.5 * dtheta);
        x += k2x;
        y += k2y;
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
