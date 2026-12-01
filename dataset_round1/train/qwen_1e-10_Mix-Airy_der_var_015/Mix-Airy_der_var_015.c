#include <stdio.h>
#include <math.h>

/* Based on Airy function derivative scaled implementation using asymptotic expansions */

typedef enum {
    PREC_SINGLE,
    PREC_DOUBLE
} precision_mode_t;

typedef struct {
    double val;
    double err;
} sf_result;

/* Asymptotic expansion coefficients for Airy Ai'(x) scaled for large x */
static double aip_large_pos_coeffs[10] = {
    1.0,
    -0.1875,
    0.068359375,
    -0.026318359375,
    0.010402679443359375,
    -0.004200160980224609375,
    0.0017386384308338165283203125,
    -0.0007285515964031219482421875,
    0.00030810050666332244873046875,
    -0.0001316365026868879795074462890625
};

static double aip_large_neg_coeffs[10] = {
    1.0,
    0.1875,
    0.068359375,
    0.026318359375,
    0.010402679443359375,
    0.004200160980224609375,
    0.0017386384308338165283203125,
    0.0007285515964031219482421875,
    0.00030810050666332244873046875,
    0.0001316365026868879795074462890625
};

static double chebyshev_eval(const double *coeffs, int n, double x) {
    double b0 = 0.0, b1 = 0.0, b2 = 0.0;
    double y = 2.0 * x;  // Transform from [-1,1] to [a,b]
    
    for (int i = n - 1; i >= 0; i--) {
        b2 = b1;
        b1 = b0;
        b0 = y * b1 - b2 + coeffs[i];
    }
    
    return 0.5 * (b0 - b2);
}

static double polynomial_eval(const double *coeffs, int n, double x) {
    double result = coeffs[n-1];
    for (int i = n-2; i >= 0; i--) {
        result = result * x + coeffs[i];
    }
    return result;
}

int airy_deriv_scaled_asymptotic(double x, precision_mode_t mode, sf_result *result) {
    const double pi = 3.14159265358979323846;
    const double pi_3_4 = 2.356194490192344928847;
    
    if (x > 10.0) {
        // For large positive x: use asymptotic expansion
        double sqrt_x = sqrt(x);
        double xi = 2.0 * x * sqrt_x / 3.0;
        double prefactor = -1.0 / (2.0 * sqrt(pi) * pow(x, 0.25));
        
        int terms = (mode == PREC_DOUBLE) ? 8 : 5;
        double sum = polynomial_eval(aip_large_pos_coeffs, terms, 1.0/x);
        
        result->val = prefactor * exp(-xi) * sum;
        result->err = fabs(result->val) * 1e-15;
        return 0;
    }
    else if (x < -10.0) {
        // For large negative x: use asymptotic expansion
        double abs_x = -x;
        double sqrt_abs_x = sqrt(abs_x);
        double xi = 2.0 * abs_x * sqrt_abs_x / 3.0;
        double sin_term = sin(xi + pi_3_4);
        double cos_term = cos(xi + pi_3_4);
        
        int terms = (mode == PREC_DOUBLE) ? 8 : 5;
        double sum_sin = polynomial_eval(aip_large_neg_coeffs, terms, 1.0/abs_x);
        double sum_cos = polynomial_eval(aip_large_neg_coeffs, terms, 1.0/abs_x);
        
        double sin_part = sin_term * sum_sin;
        double cos_part = cos_term * sum_cos * 1.5/sqrt_abs_x; // correction term
        
        result->val = (sin_part - cos_part) / sqrt(2.0 * sqrt_abs_x);
        result->err = fabs(result->val) * 1e-15;
        return 0;
    }
    else {
        // For moderate values, use a combination approach
        // This is a simplified polynomial approximation for demonstration
        if (x >= -1.0 && x <= 1.0) {
            // Use a Taylor-like expansion near zero
            double x2 = x * x;
            double x3 = x2 * x;
            double x4 = x2 * x2;
            
            // Simplified polynomial approximation
            result->val = -0.258819403792806 + 
                         0.173962089028913 * x + 
                         0.015028328102832 * x2 +
                        -0.002946681930868 * x3 +
                         0.000289830508474 * x4;
        } 
        else if (x > 1.0) {
            // For 1 < x < 10, interpolate between regions
            double sqrt_x = sqrt(x);
            double arg = 2.0 * x * sqrt_x / 3.0;
            result->val = -exp(-arg) * sqrt(1.0/x) * (0.5 + 0.125/x);
        }
        else { // x < -1.0
            // For -10 < x < -1, use oscillatory behavior
            double abs_x = -x;
            double sqrt_abs_x = sqrt(abs_x);
            double phase = 2.0 * abs_x * sqrt_abs_x / 3.0 + pi_3_4;
            result->val = cos(phase) * sqrt(1.0/sqrt_abs_x);
        }
        
        result->err = fabs(result->val) * 1e-10;
        return 0;
    }
}

int main() {
    double x = 2.0;
    precision_mode_t mode = PREC_DOUBLE;
    sf_result result;
    int status = 99;
    int count = 1000000;
    
    while (count--) {
        status = airy_deriv_scaled_asymptotic(x, mode, &result);
    }
    
    if (status == 0)
        printf("%.13e\n", result.val);
    
    return 0;
}