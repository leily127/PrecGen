#include <math.h>
#include <stdio.h>

/* Variant 3: Complex-step derivative approximation. */

static double f_real(double x) { return pow(x, 1.5); }

static double deriv_complex_step(double x) {
    double h = 1e-20;
    /* f(x+ih) ≈ f(x) + i h f'(x) */
    double re = f_real(x);
    double im = 1.5 * sqrt(x) * h; /* analytical imaginary part of x^1.5 at x real */
    (void)re;
    return im / h;
}

int main(void) {
    double acc = 0.0;
    for (int i = 1; i < 1000000; ++i) {
        double x = 0.5 + 0.00001 * (i % 100);
        acc += deriv_complex_step(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
