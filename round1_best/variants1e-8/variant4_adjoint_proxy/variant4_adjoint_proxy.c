#include <math.h>
#include <stdio.h>

/* Variant 4: Dual-number AD for derivative of x^1.5. */

typedef struct { double val, der; } dual;

static dual dual_pow(dual a, double p) {
    double v = pow(a.val, p);
    return (dual){v, p * pow(a.val, p - 1.0) * a.der};
}

static double deriv_ad(double x) {
    dual xd = {x, 1.0};
    dual y = dual_pow(xd, 1.5);
    return y.der;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 800000; ++i) {
        double x = 0.1 + 0.0001 * (i % 1000);
        acc += deriv_ad(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
