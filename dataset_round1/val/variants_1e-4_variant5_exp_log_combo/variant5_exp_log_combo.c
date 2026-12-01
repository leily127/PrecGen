#include <math.h>
#include <stdio.h>

/* Variant 5: Evaluate exp(log(x)) with scale to stress rounding. */

static double exp_log_combo(double x) {
    double l = log(x);
    return exp(l);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 500000; ++i) {
        double x = 0.1 + 0.00001 * (i % 100000);
        acc += exp_log_combo(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
