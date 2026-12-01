#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 7: Monte Carlo integration of exp(-x) on [0,1]. */

static double f(double x) { return exp(-x); }

int main(void) {
    srand(7);
    double acc = 0.0;
    for (int k = 0; k < 10000; ++k) {
        double sum = 0.0;
        for (int i = 0; i < 1000; ++i) {
            double x = rand() / (double)RAND_MAX;
            sum += f(x);
        }
        acc += sum / 1000.0;
    }
    printf("%.13e\n", acc);
    return 0;
}
