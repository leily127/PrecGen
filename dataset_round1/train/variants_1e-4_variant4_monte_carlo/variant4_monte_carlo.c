#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 4: Monte Carlo arc length estimate. */

static double funp(double x) {
    double d = 1.0;
    double s = 1.0;
    for (int k = 1; k <= 5; ++k) {
        d *= 2.0;
        s += cos(d * x);
    }
    return s;
}

static double rand01(void) { return rand() / (double)RAND_MAX; }

static double arclen_mc(int n) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) {
        double x = rand01() * M_PI;
        double fp = funp(x);
        sum += sqrt(1.0 + fp * fp);
    }
    return M_PI * sum / n;
}

int main(void) {
    srand(123);
    double acc = 0.0;
    for (int i = 0; i < 1000; ++i) acc += arclen_mc(10000);
    printf("%.13e\n", acc);
    return 0;
}
