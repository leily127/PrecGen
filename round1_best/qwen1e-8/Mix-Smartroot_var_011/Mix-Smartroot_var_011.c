#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include <time.h>
#include <stdbool.h>

#define TRUE 1
#define FALSE 0

// Mixed-precision design: Use double for less sensitive parts
double ex0_mixed(double c) {
    double a = 3.0;
    double b = 6.0;
    double discr = (b * b) - ((a * c) * 4.0);
    double tmp_1 = 0.0;

    if (((b * b) - (a * c)) > 10.0f) {
        double tmp_2;
        if (b > 0.0f) {
            tmp_2 = (c * 2.0f) / (-b - sqrt(discr)); // MIXED_PRECISION_CANDIDATE
        } else if (b < 0.0f) {
            tmp_2 = (-b + sqrt(discr)) / (a * 2.0); // MIXED_PRECISION_CANDIDATE
        } else {
            tmp_2 = (-b + sqrt(discr)) / (a * 2.0); // MIXED_PRECISION_CANDIDATE
        }
        tmp_1 = tmp_2;
    } else {
        tmp_1 = (-b + sqrt(discr)) / (a * 2.0); // MIXED_PRECISION_CANDIDATE
    }

    return tmp_1;
}

int main() {
    double c1 = 2.0; // Input parameter in float

    int count = 10000000;
    double result = 0.0;

    while (count--) {
        result += (double)ex0_mixed(c1); // Cast to double for accumulation
    }

    // Output result with same precision as original
    printf("%.13f", result);

    return 0;
}