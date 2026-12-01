#include <stdio.h>
#include <math.h>

#define MIXED_PRECISION_CANDIDATE

double safe_exp_mult(const double x, const double y) {
    if (y == 0.0f) {
        return 0.0;
    }
    const double ay = fabsf(y);
    const double ex = expl(x); // MIXED_PRECISION_CANDIDATE
    const double val = (double)(ay * ex);
    return val;
}

int main() {
    double x = 1.5;
    double y = 2.0;
    double result = 0.0;
    int count = 5000000;

    while (count--) {
        result = safe_exp_mult(x, y);
    }

    printf("%.13E\n", (double)result);
    return 0;
}