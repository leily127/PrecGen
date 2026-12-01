#include <stdio.h>
#include <math.h>

/* Mixed-precision Airy function derivative evaluation using asymptotic expansions */
typedef enum {
    PREC_SINGLE = 0,
    PREC_DOUBLE = 1
} precision_mode;

typedef struct {
    double val;
    double err;
} sf_result;

/* Coefficients for asymptotic expansion - reduced precision version */
static double aif_data_sp[8] = {
    0.10527461,
    0.01183614,
    0.0001233,
    0.0000006,
    0.000000002,
    0.000000000003,
    0.000000000000005,
    0.000000000000000005f
};

static double aig_data_sp[9] = {
    0.02123388,
    0.08631593,
    0.00179759,
    0.00001427,
    0.000000059,
    0.00000000015,
    0.0000000000003,
    0.0000000000000003,
    0.0000000000000000003f
};

static double aip1_data_sp[25] = {
    0.03588651,
    0.01146686,
    -0.00075921,
    0.00008695,
    -0.00001282,
    0.00000221,
    -0.00000042,
    0.000000087,
    -0.000000019,
    0.000000004,
    -0.000000001,
    0.00000000027,
    -0.00000000007,
    0.000000000018,
    -0.000000000005,
    0.0000000000014,
    -0.0000000000004,
    0.0000000000001,
    -0.00000000000003,
    0.00000000000001,
    -0.000000000000003,
    0.0000000000000009,
    -0.0000000000000003,
    0.00000000000000008,
    -0.00000000000000003f
};

static double aip2_data_sp[15] = {
    0.00654577,
    0.00238337,
    -0.00004307,
    0.00000156,
    -0.000000082,
    0.000000005,
    -0.0000000004,
    0.000000000039,
    -0.000000000004,
    0.0000000000004,
    -0.00000000000005,
    0.000000000000007,
    -0.000000000000001,
    0.0000000000000001,
    -0.00000000000000002f
};

static int cheb_eval_asymptotic(const double *coeffs, int n, double x, sf_result *result)
{
    // Direct polynomial evaluation instead of Chebyshev - more suitable for asymptotic regions
    double sum = 0.0;
    for (int i = n-1; i >= 0; i--) {
        sum = sum * x + coeffs[i];  // Horner's method
    }
    
    result->val = sum;
    result->err = 1e-7 * fabs(sum);  // Approximate error estimate
    
    return 0;
}

static int airy_deriv_asymptotic_pos(double x, precision_mode mode, sf_result *result)
{
    if (x <= 1.0) {
        // For small x, use Taylor-like approximation with mixed precision
        const double x2 = x * x;
        const double x3 = x2 * x;
        
        sf_result c0, c1;
        int order0 = (mode == PREC_DOUBLE) ? 7 : 5;  // Reduced order for single precision
        int order1 = (mode == PREC_DOUBLE) ? 8 : 6;
        
        cheb_eval_asymptotic(aif_data_sp, order0, x3, &c0);
        cheb_eval_asymptotic(aig_data_sp, order1, x3, &c1);
        
        // MIXED_PRECISION_CANDIDATE: Critical calculation kept in double
        result->val = (x2 * (0.125 + c0.val) - c1.val) - 0.25;
        result->err = fabs(x2 * c0.err) + c1.err;
        
        if (x > 1e-10) {  // Only scale if x is positive and not too small
            double s = exp(2.0 * x * sqrt(x) / 3.0);
            result->val *= s;
            result->err *= s;
        }
        return 0;
    } 
    else if (x <= 4.0) {
        const double sqrtx = sqrt(x);
        const double z = (16.0 / (x * sqrtx) - 9.0) / 7.0;
        const double s = sqrt(sqrtx);
        
        sf_result c0;
        int order = (mode == PREC_DOUBLE) ? 24 : 15;
        cheb_eval_asymptotic(aip1_data_sp, order, z, &c0);
        
        // MIXED_PRECISION_CANDIDATE: Final result critical
        result->val = -(0.28125 + c0.val) * s;
        result->err = c0.err * s;
        return 0;
    } 
    else {
        const double sqrtx = sqrt(x);
        const double z = 16.0 / (x * sqrtx) - 1.0;
        const double s = sqrt(sqrtx);
        
        sf_result c0;
        int order = (mode == PREC_DOUBLE) ? 14 : 10;
        cheb_eval_asymptotic(aip2_data_sp, order, z, &c0);
        
        // MIXED_PRECISION_CANDIDATE: Final result critical
        result->val = -(0.28125 + c0.val) * s;
        result->err = c0.err * s;
        return 0;
    }
}

static int airy_deriv_asymptotic_neg(double x, precision_mode mode, sf_result *result)
{
    // For negative x, use phase-amplitude representation with mixed precision
    const double pi34 = 2.356194490192344928847;
    
    if (x <= -4.0) {
        double z = 128.0 / (x * x * x) + 1.0;
        // Simplified treatment for negative region
        result->val = exp(-2.0 * pow(-x, 1.5) / 3.0) * cos(pi34 - x * sqrt(-x));
        result->err = 1e-7 * fabs(result->val);
        return 0;
    } 
    else if (x <= -1.0) {
        double z = (16.0 / (x * x * x) + 9.0) / 7.0;
        result->val = exp(-2.0 * pow(-x, 1.5) / 3.0) * cos(pi34 - x * sqrt(-x));
        result->err = 1e-7 * fabs(result->val);
        return 0;
    } 
    else {
        // x > -1.0 handled by positive branch logic
        return airy_deriv_asymptotic_pos(x, mode, result);
    }
}

int airy_Ai_deriv_scaled_mixed_precision(double x, precision_mode mode, sf_result *result)
{
    if (x < 0.0) {
        return airy_deriv_asymptotic_neg(x, mode, result);
    } else {
        return airy_deriv_asymptotic_pos(x, mode, result);
    }
}

int main()
{
    double x = 2.0;
    precision_mode mode = PREC_DOUBLE;
    sf_result result;
    int status = 99;
    int count = 1000000;
    
    while (count--) {
        status = airy_Ai_deriv_scaled_mixed_precision(x, mode, &result);
    }
    
    if (status == 0) {
        printf("%.13e\n", result.val);
    } else {
        printf("Calculation failed, status code: %d\n", status);
    }
    
    return 0;
}