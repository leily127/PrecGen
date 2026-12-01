#include <math.h>
#include <stdio.h>

/* Variant 6: Kahan-compensated Simpson sum. */

static double f(double x) { return sin(x); }

int main(void) {
    int n = 10000;
    double a = 0.0, b = M_PI;
    double h = (b - a) / n;
    double sum = 0.0, c = 0.0;
    for (int i = 0; i <= n; ++i) {
        double x = a + i * h;
        double w = (i == 0 || i == n) ? 1.0 : (i % 2 ? 4.0 : 2.0);
        double y = w * f(x) - c;
        double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    double acc = 0.0;
    for (int i = 0; i < 1000; ++i) acc += sum * h / 3.0;
    printf("%.13e\n", acc);
    return 0;
}
