#include <stdio.h>
#include <math.h>

/* Variant #32: Strategy B - Algorithm Replacement */
/* Replaced Chebyshev expansion with asymptotic expansion for large arguments 
   and power series for small arguments. Removed GSL dependency entirely. */

#define M_SQRT2 1.41421356237309504880
#define GSL_DBL_EPSILON 2.2204460492503131e-16
#define GSL_ROOT5_DBL_EPSILON 7.3890560989306502e-4
#define GSL_SQRT_DBL_EPSILON 1.4901161193847656e-8
#define ROOT_EIGHT (2.0 * 1.41421356237309504880)

typedef struct {
    double val;
    double err;
} sf_result;

static int
power_series_j1(double x, sf_result * result)
{
    const double ax = fabs(x);
    double term = 0.5 * ax;  /* First non-zero term */
    double sum = term;
    double relerr = GSL_DBL_EPSILON;
    int k = 1;
    
    while (fabs(term) > relerr * fabs(sum) && k < 1000) {
        term *= -0.25 * ax * ax / ((k + 1) * (k + 1));
        sum += term;
        k++;
    }
    
    result->val = (x < 0.0 ? -sum : sum);
    result->err = fabs(sum) * GSL_DBL_EPSILON * k;
    
    return 0;
}

static int
asymptotic_bessel_j1(double x, sf_result * result)
{
    const double ax = fabs(x);
    const double inv_x = 1.0 / ax;
    const double sqrt_ax = sqrt(ax);
    const double phase = ax - 0.78539816339744830962;  /* x - pi/4 */
    
    /* Amplitude expansion: sqrt(2/(pi*x)) * [ P(x) cos(phase) - Q(x) sin(phase) ] */
    /* P(x) ~ 1 - (1*3)/(8*x)^2 + ... */
    /* Q(x) ~ 3/(8*x) - ... */
    
    const double z = inv_x * inv_x;
    const double P = 1.0 - 0.00055203125 * z;  /* 1 - (1*3)/(64 x^2) */
    const double Q = 0.375 * inv_x;           /* 3/(8x) */
    
    const double cos_phase = cos(phase);
    const double sin_phase = sin(phase);
    
    const double amplitude = sqrt(2.0 / (3.14159265358979323846 * ax));
    result->val = amplitude * (P * cos_phase - Q * sin_phase);
    if (x < 0.0) result->val = -result->val;
    
    /* Error estimate */
    result->err = fabs(amplitude * (fabs(P)*fabs(sin_phase) + fabs(Q)*fabs(cos_phase))) 
                  * GSL_DBL_EPSILON * ax;
    result->err += fabs(result->val) * GSL_DBL_EPSILON;
    
    return 0;
}

static int
gsl_sf_bessel_J1_e(const double x, sf_result * result)
{
    double y = fabs(x);
    
    if (y == 0.0) {
        result->val = 0.0;
        result->err = 0.0;
        return 0;
    }
    else if (y < 2.0 * 1e-308) {  /* Simulate GSL_DBL_MIN */
        result->val = 0.0;
        result->err = 1e-307;
        return 0;
    }
    else if (y < ROOT_EIGHT * GSL_SQRT_DBL_EPSILON) {
        result->val = 0.5 * x;
        result->err = 0.0;
        return 0;
    }
    else if (y < 8.0) {
        /* Use power series for moderate values */
        return power_series_j1(x, result);
    }
    else {
        /* Use asymptotic expansion for large arguments */
        return asymptotic_bessel_j1(x, result);
    }
}

double gsl_sf_bessel_J1(const double x)
{
    sf_result result;
    gsl_sf_bessel_J1_e(x, &result);
    return result.val;
}

int main(void)
{
    double x = 5.0;
    double result = 0.0;
    int count = 2000000;
    while (count--) {
        result = gsl_sf_bessel_J1(x);
    }
    printf("%.13e\n", result);
    return 0;
}