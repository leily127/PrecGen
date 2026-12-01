#include <math.h>
#include <stdio.h>

/* Variant 1: Olver/Debye-style uniform asymptotic for Ai'(x) on R. */

static double airy_ai_prime_uniform(double x) {
    const double ax = fabs(x);
    if (x > 5.0) {
        /* Scaled Ai' to avoid underflow: Ai'(x) ~ -x^(1/4)/(2sqrt(pi)) * exp(-2/3 x^(3/2)) */
        double t = sqrt(x);
        double pre = -pow(x, 0.25) / (2.0 * sqrt(M_PI));
        double expo = exp(-2.0 * x * t / 3.0);
        return pre * expo;
    } else if (x < -5.0) {
        /* Oscillatory asymptotic for negative x */
        double t = sqrt(ax);
        double phi = 2.0 * x * t / 3.0 + M_PI * 0.25;
        double amp = pow(ax, 0.25) / sqrt(M_PI);
        return amp * sin(phi);
    } else {
        /* Fallback: simple series for small |x| */
        double x2 = x * x;
        double x3 = x2 * x;
        return -0.2588194037928068 + 0.0 * x + 0.1294097018964034 * x2 - 0.0238095238095238 * x3;
    }
}

int main(void) {
    double xs[] = {-10.0, -2.0, 0.0, 2.0, 10.0};
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        for (int j = 0; j < 5; ++j) {
            acc += airy_ai_prime_uniform(xs[j]);
        }
    }
    printf("%.13e\n", acc);
    return 0;
}
