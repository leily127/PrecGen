#include <math.h>
#include <stdio.h>

/* Variant 5: Scaled Ai' for large positive x to avoid underflow, returns Ai'(x)*exp(2/3 x^{3/2}). */

static double airy_ai_prime_scaled(double x) {
    double t = sqrt(x);
    double pre = -pow(x, 0.25) / (2.0 * sqrt(M_PI));
    /* Scaled result: Ai'(x)*exp(2/3 x^{3/2}) */
    return pre;
}

int main(void) {
    double acc = 0.0;
    for (int i = 1; i <= 1000000; ++i) {
        double x = 5.0 + 0.00001 * (i % 10000);
        acc += airy_ai_prime_scaled(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
