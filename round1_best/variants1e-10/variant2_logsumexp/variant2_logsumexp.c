#include <math.h>
#include <stdio.h>

/* Variant 2: Log-sum-exp stabilized Hartmann3. */

static double hartmann3_lse(double x1, double x2, double x3) {
    double e1 = (3.0 * (x1 - 0.3689) * (x1 - 0.3689)) + (10.0 * (x2 - 0.117) * (x2 - 0.117)) + (30.0 * (x3 - 0.2673) * (x3 - 0.2673));
    double e2 = (0.1 * (x1 - 0.4699) * (x1 - 0.4699)) + (10.0 * (x2 - 0.4387) * (x2 - 0.4387)) + (35.0 * (x3 - 0.747) * (x3 - 0.747));
    double e3 = (3.0 * (x1 - 0.1091) * (x1 - 0.1091)) + (10.0 * (x2 - 0.8732) * (x2 - 0.8732)) + (30.0 * (x3 - 0.5547) * (x3 - 0.5547));
    double e4 = (0.1 * (x1 - 0.03815) * (x1 - 0.03815)) + (10.0 * (x2 - 0.5743) * (x2 - 0.5743)) + (35.0 * (x3 - 0.8828) * (x3 - 0.8828));
    double t1 = -e1 + log(1.0);
    double t2 = -e2 + log(1.2);
    double t3 = -e3 + log(3.0);
    double t4 = -e4 + log(3.2);
    double m = fmax(fmax(t1, t2), fmax(t3, t4));
    double s = exp(t1 - m) + exp(t2 - m) + exp(t3 - m) + exp(t4 - m);
    return -exp(m) * s;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 4000000; ++i) {
        acc += hartmann3_lse(0.5, 0.7, 0.9);
    }
    printf("%.13e\n", acc);
    return 0;
}
