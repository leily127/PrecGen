#include <math.h>
#include <stdio.h>

/* Variant 8: Dual-number derivative for f(x)=cos(x)-x. */

typedef struct { double val, der; } dual;

static dual f_dual(dual x) {
    return (dual){cos(x.val) - x.val, -sin(x.val) * x.der - x.der};
}

int main(void) {
    dual x = {0.5, 1.0};
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        dual fx = f_dual(x);
        x.val -= fx.val / fx.der;
        acc += x.val;
    }
    printf("%.13e\n", acc);
    return 0;
}
