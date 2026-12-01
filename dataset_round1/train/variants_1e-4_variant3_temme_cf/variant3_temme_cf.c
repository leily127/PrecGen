#include <math.h>
#include <stdio.h>

/* Variant 3: Simple continued fraction for J1/Y1 ratio (Temme-like) and rebuild J1 magnitude. */

static double j1_cf(double x) {
    double tiny = 1e-12;
    double f = 0.0, C = tiny, D = 0.0;
    for (int k = 1; k < 50; ++k) {
        double a = -k * k;
        double b = 2.0 * k + 1.0;
        D = b + a * D;
        if (fabs(D) < tiny) D = tiny;
        C = b + a / C;
        if (fabs(C) < tiny) C = tiny;
        D = 1.0 / D;
        double delta = C * D;
        f = (k == 1) ? delta : f * delta;
        if (fabs(delta - 1.0) < 1e-10) break;
    }
    /* crude magnitude using sine envelope */
    return f * sin(x) / x;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 400000; ++i) {
        double x = 0.1 + 0.0005 * (i % 2000);
        acc += j1_cf(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
