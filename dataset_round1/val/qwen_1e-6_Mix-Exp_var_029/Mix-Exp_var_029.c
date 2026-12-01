#include <stdio.h>
#include <math.h>

#define MIXED_PRECISION_CANDIDATE

// Mixed-precision implementation of exp_mult function
double mixed_exp_mult(const double x, const double y) {
    // Use single precision for exponentiation when possible
    double ex = (float)exp((float)x); 
    #ifdef MIXED_PRECISION_CANDIDATE
        if (ex > 1e30 || ex < 1e-30) {
            // Switch to double precision for extreme values
            ex = (float)exp(x);
        }
    #endif
    
    return (double)y * (double)ex;
}

int main() {
    double x = 1.5;  // Use double for x
    double y = 2.0;

    int count = 5000000;
    double result = 0;

    while (count--) {
        result = mixed_exp_mult(x, y);
    }

    printf("%.13E\n", result);
    return 0;
}