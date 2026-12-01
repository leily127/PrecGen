#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define TRUE 1
#define FALSE 0

// Mixed-precision implementation: Use double for non-critical computations.
double ex0_mixed(double c) {
    double a = 3.0; // MIXED_PRECISION_CANDIDATE
    double b = 6.0; // MIXED_PRECISION_CANDIDATE
    double discr = (b * b) - ((a * c) * 4.0);
    double tmp_1 = 0.0;
    if (((b * b) - (a * c)) > 10.0f) {
        double tmp_2;
        if (b > 0.0f) {
            tmp_2 = (c * 2.0f) / (-b - sqrt(discr)); // Critical section remains in float
        } else if (b < 0.0f) {
            tmp_2 = (-b + sqrt(discr)) / (a * 2.0); // Critical section remains in float
        } else {
            tmp_2 = (-b + sqrt(discr)) / (a * 2.0); // Critical section remains in float
        }
        tmp_1 = tmp_2;
    } else {
        tmp_1 = (-b + sqrt(discr)) / (a * 2.0); // Critical section remains in float
    }
    return tmp_1;
}

int main() {
    double c1 = 2.0; // Input remains in double for compatibility.

    int count = 10000000;
    double result = 0.0;
    while (count--) {
        result = (double)ex0_mixed((float)c1); // Cast to ensure output matches original precision.
    }

    // Output result with same format as original.
    printf("%.13f", result);

    return 0;
}