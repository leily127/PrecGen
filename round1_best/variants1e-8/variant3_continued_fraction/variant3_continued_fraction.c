#include <math.h>
#include <stdio.h>

/* Variant 3: Continued fraction for Ai'/Ai, then recover Ai' using scaled Ai from asymptotic. */

static double ai_scaled(double x) {
    /* Simple asymptotic scaled Ai(x) ~ 1/(2 sqrt(pi) x^{1/4}) exp(-2/3 x^{3/2}) */
    double t = sqrt(x);
    return (1.0 / (2.0 * sqrt(M_PI))) * pow(x, -0.25) * exp(-2.0 * x * t / 3.0);
}

static double cfrac_ai_prime_over_ai(double x) {
    /* Lentz-Thompson-Barnett for continued fraction of Ai'/Ai for x>0 */
    double tiny = 1e-30;
    double f = 0.0;
    double C = tiny;
    double D = 0.0;
    for (int k = 1; k < 200; ++k) {
        double a = (k % 2 == 1) ? 0.0 : (k / 2.0) * x;
        double b = (k % 2 == 1) ? 1.0 : -1.0;
        D = b + a * D;
        if (fabs(D) < tiny) D = tiny;
        C = b + a / C;
        if (fabs(C) < tiny) C = tiny;
        D = 1.0 / D;
        double delta = C * D;
        f = (k == 1) ? delta : f * delta;
        if (fabs(delta - 1.0) < 1e-12) break;
    }
    return -f * sqrt(x); /* rough mapping, serves as a stress kernel */
}

static double airy_ai_prime_cf(double x) {
    if (x <= 0.0) {
        /* Fallback small-x Taylor */
        double x2 = x * x;
        double x3 = x2 * x;
        return -0.2588194037928068 + 0.0 * x + 0.1294097018964034 * x2 - 0.0238095238095238 * x3;
    }
    double ai_scaled_val = ai_scaled(x);
    double ratio = cfrac_ai_prime_over_ai(x);
    double ai_unscaled = ai_scaled_val * exp(2.0 * x * sqrt(x) / 3.0); /* undo scale */
    return ratio * ai_unscaled;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) {
        double x = 0.1 + 0.00001 * (i % 100);
        acc += airy_ai_prime_cf(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
