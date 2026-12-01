#include <math.h>
#include <stdio.h>

/* Variant 7: log-scaling strategy: compute log(y*exp(x)) and back. */

static double expmult_logscale(double x, double y) {
    double lx = x + log(fabs(y));
    double sgn = (y < 0) ? -1.0 : 1.0;
    return sgn * exp(lx);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 400000; ++i) {
        double x = 5.0 + 0.001 * (i % 1000);
        acc += expmult_logscale(x, 2.0);
    }
    printf("%.13e\n", acc);
    return 0;
}
