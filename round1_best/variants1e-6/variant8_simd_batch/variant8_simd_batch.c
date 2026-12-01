#include <math.h>
#include <stdio.h>

/* Variant 8: Batch trapezoid for multiple functions. */

static double f1(double x) { return sin(x); }
static double f2(double x) { return cos(x); }
static double f3(double x) { return exp(-x); }

int main(void) {
    int n = 10000;
    double a = 0.0, b = 1.0, h = (b - a) / n;
    double acc = 0.0;
    for (int k = 0; k < 1000; ++k) {
        double s1 = 0.5 * (f1(a) + f1(b));
        double s2 = 0.5 * (f2(a) + f2(b));
        double s3 = 0.5 * (f3(a) + f3(b));
        for (int i = 1; i < n; ++i) {
            double x = a + i * h;
            s1 += f1(x);
            s2 += f2(x);
            s3 += f3(x);
        }
        acc += (s1 + s2 + s3) * h;
    }
    printf("%.13e\n", acc);
    return 0;
}
