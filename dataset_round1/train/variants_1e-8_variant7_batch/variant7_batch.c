#include <math.h>
#include <stdio.h>

/* Variant 7: Batch integrate multiple functions. */

static double f1(double x) { return sin(x); }
static double f2(double x) { return cos(x); }
static double f3(double x) { return exp(-x); }

int main(void) {
    int n = 10000;
    double a = 0.0, b = 1.0;
    double h = (b - a) / n;
    double acc = 0.0;
    for (int k = 0; k < 100; ++k) {
        double s1 = 0.0, s2 = 0.0, s3 = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = a + i * h;
            double w = (i == 0 || i == n) ? 1.0 : (i % 2 ? 4.0 : 2.0);
            s1 += w * f1(x);
            s2 += w * f2(x);
            s3 += w * f3(x);
        }
        acc += (s1 + s2 + s3) * h / 3.0;
    }
    printf("%.13e\n", acc);
    return 0;
}
