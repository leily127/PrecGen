#include <math.h>
#include <stdio.h>

/* Variant 2: Bogacki-Shampine 3(2) for y'=-y. */

int main(void) {
    double y = 1.0;
    double t = 0.0, h = 0.01;
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        double k1 = -y;
        double k2 = -(y + 0.5*h*k1);
        double k3 = -(y + 0.75*h*k2);
        double y3 = y + h*(2.0/9.0*k1 + 1.0/3.0*k2 + 4.0/9.0*k3);
        double k4 = -y3;
        y = y3;
        t += h;
        acc += y + 0.1 * (k4 - k3);
    }
    printf("%.13e\n", acc);
    return 0;
}
