#include <stdio.h>
#include <math.h>
#include <float.h>

typedef struct {
    double val;
    double err;
} custom_result;

int custom_exp_mult_e(const double x, const double y, custom_result * result) {
    const double ay = fabs(y);

    if (y == 0.0) {
        result->val = 0.0;
        result->err = 0.0;
        return 0;
    } else if ((x < 0.5 * log(DBL_MAX) && x > 0.5 * log(DBL_MIN)) &&
               (ay < 0.8 * sqrt(DBL_MAX) && ay > 1.2 * sqrt(DBL_MIN))) {
        const double ex = exp(x);
        result->val = y * ex;
        result->err = (2.0 + fabs(x)) * DBL_EPSILON * fabs(result->val);
        return 0;
    } else {
        const double ly = log(ay);
        const double lnr = x + ly;

        if (lnr > log(DBL_MAX) - 0.01) {
            result->val = INFINITY;
            result->err = INFINITY;
            return 1;
        } else if (lnr < log(DBL_MIN) + 0.01) {
            result->val = 0.0;
            result->err = 0.0;
            return 2;
        } else {
            const double sy = (y >= 0) ? 1.0 : -1.0;
            const double M = floor(x);
            const double N = floor(ly);
            const double a = x - M;
            const double b = ly - N;
            const double berr = 2.0 * DBL_EPSILON * (fabs(ly) + fabs(N));
            result->val = sy * exp(M + N) * exp(a + b);
            result->err = berr * fabs(result->val);
            result->err += 2.0 * DBL_EPSILON * (M + N + 1.0) * fabs(result->val);
            return 0;
        }
    }
}

int main() {
    double x = 1.5;
    double y = 2.0;

    custom_result result;
    int count = 5000000;
    int status = 99;

    while (count--) {
        status = custom_exp_mult_e(x, y, &result);
    }

    if (status == 0) {
        printf("%.13E\n", result.val);
    } else {
        printf("Error in computation with status %d\n", status);
    }

    return 0;
}