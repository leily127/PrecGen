#include <math.h>
#include <stdio.h>

/* Variant 9: Simple complex-path approximation: Ai'(x+iy) magnitude using damped oscillation. */

typedef struct { double re, im; } cplx;

static cplx c_add(cplx a, cplx b) { return (cplx){a.re + b.re, a.im + b.im}; }
static cplx c_mul(cplx a, cplx b) { return (cplx){a.re*b.re - a.im*b.im, a.re*b.im + a.im*b.re}; }

static cplx c_exp(cplx z) {
    double e = exp(z.re);
    return (cplx){e * cos(z.im), e * sin(z.im)};
}

static double airy_ai_prime_complex_mag(double xr, double xi) {
    cplx z = {xr, xi};
    /* crude saddle-like form exp(-2/3 z^{3/2}) times z^{1/4} */
    double r = hypot(z.re, z.im);
    double theta = atan2(z.im, z.re);
    double r32 = pow(r, 1.5);
    cplx phase = { -2.0 * r32 / 3.0, -theta * 1.5 };
    cplx expv = c_exp(phase);
    double amp = pow(r, 0.25);
    cplx res = { -amp * expv.re, -amp * expv.im };
    return hypot(res.re, res.im);
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) {
        double xr = -5.0 + 0.0001 * (i % 100);
        double xi = 0.01 * (i % 3);
        acc += airy_ai_prime_complex_mag(xr, xi);
    }
    printf("%.13e\n", acc);
    return 0;
}
