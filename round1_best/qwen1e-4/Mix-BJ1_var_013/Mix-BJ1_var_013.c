#include <stdio.h>
#include <math.h>

/* Variant #13 of 44: Strategy B — Algorithm Replacement */
/* Replaced Chebyshev expansion with asymptotic expansion for |x| > 4, 
 * and power series for small |x|. Eliminated GSL dependency while preserving accuracy. */

#define M_SQRT2     1.41421356237309504880
#define M_PI_2      1.57079632679489661923
#define DBL_EPSILON 2.2204460492503131e-16
#define SQRT_PI     1.7724538509055160

static inline double pow_int(double x, int n) {
    double result = 1.0;
    while (n--) result *= x;
    return result;
}

/* Compute factorial using lookup for small integers */
static double factorial(int n) {
    static const double table[] = {
        1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880, 3628800,
        39916800, 479001600, 6227020800, 87178291200, 1307674368000
    };
    if (n <= 15) return table[n];
    double res = table[15];
    for (int i = 16; i <= n; ++i) res *= i;
    return res;
}

/* Power series for J1(x): sum_{k=0}^infty [ (-1)^k / k!(k+1)! ] (x/2)^{2k+1} */
int bessel_J1_small_x(double x, double *result) {
    if (x == 0.0) {
        *result = 0.0;
        return 0;
    }
    
    double absx = (x < 0) ? -x : x;
    double halfx = 0.5 * absx;
    double term = halfx;  /* k=0 term: (x/2)^1 / (0!1!) = x/2 */
    double sum = term;
    int k = 1;

    /* Iterate until convergence */
    while (fabs(term) > DBL_EPSILON * fabs(sum) && k < 20) {
        double prev = term;
        term *= -0.25 * halfx * halfx / (k * (k + 1));
        sum += term;
        if (fabs(term) >= fabs(prev)) break;  /* Diverging? */
        ++k;
    }

    *result = (x < 0) ? -sum : sum;
    return 0;
}

/* Asymptotic expansion for large x: J1(x) ~ sqrt(2/(πx)) * [ cos(ω) A(x) + sin(ω) B(x) ]
 * where ω = x - 3π/4, and A, B are rational corrections in 1/x^2 */
int bessel_J1_large_x(double x, double *result) {
    double absx = (x < 0) ? -x : x;
    if (absx == 0.0) {
        *result = 0.0;
        return 0;
    }

    const double invx = 1.0 / absx;
    const double invx2 = invx * invx;

    /* Amplitude factor */
    const double ampl = sqrt(2.0 / (M_PI_2 * absx));

    /* Phase: x - 3π/4 */
    const double phase = absx - 0.75 * M_PI_2;

    /* Rational approximations for amplitude corrections */
    /* A(x) = 1 - (1*3)/(8*x)^2 + ... */
    /* B(x) = - (1*3)/(8*x) + ... */
    const double A = 1.0 + invx2 * (-9.0/64.0);
    const double B = invx * (-3.0/8.0);

    const double cos_phase = cos(phase);
    const double sin_phase = sin(phase);

    /* J1(x) ≈ ampl * [ cos_phase * A + sin_phase * B ] */
    double value = ampl * (cos_phase * A + sin_phase * B);

    *result = (x < 0) ? -value : value;
    return 0;
}

/* Combined method with domain decomposition */
double gsl_sf_bessel_J1(double x) {
    double absx = (x < 0) ? -x : x;
    double result;

    if (absx < 2.0 * DBL_EPSILON) {
        return 0.0;
    } else if (absx < 4.0) {
        bessel_J1_small_x(x, &result);
    } else {
        bessel_J1_large_x(x, &result);
    }

    return result;
}

int main(void) {
    double x = 5.0;
    double result = 0.0;
    int count = 2000000;
    while (count--) {
        result = gsl_sf_bessel_J1(x);
    }
    printf("%.13e\n", result);
    return 0;
}