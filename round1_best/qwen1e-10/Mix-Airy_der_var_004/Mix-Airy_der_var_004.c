#include <stdio.h>
#include <math.h>

/* Mixed-precision Airy function derivative scaled evaluation using power series instead of Chebyshev */
/* Strategy: Algorithm Replacement (B) with Mixed Precision (D) */

typedef struct {
    double *coeffs;
    int order;
} power_series;

static double aif_coeffs[8] = {
    0.1052746, 0.0118361, 0.0001233, 0.0000006,
    0.000000002, 0.000000000004, 0.000000000000005, 0.000000000000000005f
};

static double aig_coeffs[9] = {
    0.0212339, 0.0863159, 0.0017976, 0.0000143,
    0.00000006, 0.00000000015, 0.0000000000003, 0.0000000000000003, 0.0000000000000000003f
};

static double aip1_coeffs[25] = {
    0.0358865, 0.0114669, -0.0007592, 0.0000869,
    -0.0000128, 0.0000022, -0.0000004, 0.000000087,
    -0.000000019, 0.000000004, -0.000000001, 0.00000000027,
    -0.00000000007, 0.000000000018, -0.000000000005, 0.0000000000014,
    -0.0000000000004, 0.0000000000001, -0.00000000000003, 0.00000000000001,
    -0.000000000000003, 0.0000000000000009, -0.0000000000000003, 0.00000000000000008,
    -0.000000000000000026f
};

static double aip2_coeffs[15] = {
    0.0065458, 0.0023834, -0.0000431, 0.0000016,
    -0.00000008, 0.000000005, -0.0000000004, 0.000000000039,
    -0.000000000004, 0.0000000000004, -0.00000000000005, 0.000000000000007,
    -0.000000000000001, 0.0000000000000001, -0.00000000000000002f
};

static double an22_coeffs[33] = {
    0.0537419, -0.0126661, -0.0011924, -0.0002032,
    -0.0000446, -0.0000113, -0.0000032, -0.0000009,
    -0.0000003, -0.0000001, -0.00000003, -0.000000011,
    -0.000000004, -0.00000000014, -0.000000000053, -0.00000000002,
    -0.000000000007, -0.0000000000028, -0.0000000000011, -0.00000000000042,
    -0.00000000000016, -0.000000000000065, -0.000000000000026, -0.00000000000001,
    -0.000000000000004, -0.0000000000000017, -0.00000000000000068, -0.00000000000000028,
    -0.00000000000000011, -0.000000000000000046, -0.000000000000000019, -0.000000000000000008,
    -0.0000000000000000034f
};

static double aph2_coeffs[32] = {
    -0.2057089, 0.0422197, 0.0020483, 0.0002608,
    0.0000475, 0.0000105, 0.0000026, 0.00000072,
    0.00000021, 0.000000064, 0.000000021, 0.000000007,
    0.0000000023, 0.0000000008, 0.00000000028, 0.0000000001,
    0.000000000037, 0.000000000014, 0.0000000000051, 0.0000000000019,
    0.00000000000074, 0.00000000000028, 0.00000000000011, 0.000000000000043,
    0.000000000000017, 0.0000000000000068, 0.0000000000000027, 0.0000000000000011,
    0.00000000000000044, 0.00000000000000018, 0.000000000000000072, 0.000000000000000003f
};

// MIXED_PRECISION_CANDIDATE: Using double for series coefficients where precision loss is acceptable
static double evaluate_power_series(double *coeffs, int n, double x) {
    double result = coeffs[n-1];
    for (int i = n-2; i >= 0; i--) {
        result = result * x + coeffs[i];
    }
    return result;
}

static double airy_deriv_scaled_power_series(double x) {
    if (x < -1.0) {
        // For x < -1, use asymptotic approximation with modified phase
        double sqx = sqrt(-x);
        double z = 16.0 / (x * x * x);  // MIXED_PRECISION_CANDIDATE
        
        // Use power series instead of Chebyshev
        double a_n = 0.3125 + evaluate_power_series(an22_coeffs, 33, z);
        double phi = -0.625 + evaluate_power_series(aph2_coeffs, 32, z);
        
        double ampl = sqrt(a_n * sqx);
        double result = ampl * cos(2.356194490192344928847 - x * sqx * phi);
        return result;
    } 
    else if (x <= 1.0) {
        double x3 = x * x * x;
        double x2 = x * x;
        
        // Power series evaluation instead of Chebyshev
        double c0 = evaluate_power_series(aif_coeffs, 8, x3);
        double c1 = evaluate_power_series(aig_coeffs, 9, x3);
        
        double result = (x2 * (0.125 + c0) - c1) - 0.25;
        
        if (x > 0.0) {
            double s = exp(2.0 * x * sqrt(x) / 3.0);
            result *= s;
        }
        return result;
    } 
    else if (x <= 4.0) {
        double sqrtx = sqrt(x);
        double z = (16.0 / (x * sqrtx) - 9.0) / 7.0;
        double s = sqrt(sqrtx);
        
        double c0 = evaluate_power_series(aip1_coeffs, 25, z);
        return -(0.28125 + c0) * s;
    } 
    else {
        double sqrtx = sqrt(x);
        double z = 16.0 / (x * sqrtx) - 1.0;
        double s = sqrt(sqrtx);
        
        double c0 = evaluate_power_series(aip2_coeffs, 15, z);
        return -(0.28125 + c0) * s;
    }
}

int main() {
    double x = 2.0;
    int count = 1000000;
    double result = 0.0;
    
    while (count--) {
        result = airy_deriv_scaled_power_series(x);
    }
    
    printf("%.13e\n", result);
    return 0;
}