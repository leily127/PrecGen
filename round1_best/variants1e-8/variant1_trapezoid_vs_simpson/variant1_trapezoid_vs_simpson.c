#include <math.h>
#include <stdio.h>

/* Variant 1: Compare trapezoid vs Simpson for sin(x) on [0,pi]. */

static double trap(int n) {
    double a = 0.0, b = M_PI;
    double h = (b - a) / n;
    double sum = 0.5 * (sin(a) + sin(b));
    for (int i = 1; i < n; ++i) sum += sin(a + i * h);
    return sum * h;
}

static double simp(int n) {
    double a = 0.0, b = M_PI;
    double h = (b - a) / n;
    double sum = 0.0;
    for (int i = 0; i <= n; ++i) {
        double x = a + i * h;
        double w = (i == 0 || i == n) ? 1.0 : (i % 2 ? 4.0 : 2.0);
        sum += w * sin(x);
    }
    return sum * h / 3.0;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 1000; ++i) {
        acc += trap(1000) + simp(1000);
    }
    printf("%.13e\n", acc);
    return 0;
}
