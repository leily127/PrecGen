#include <math.h>
#include <stdio.h>

/* Variant 6: Complex log magnitude/phase. */

typedef struct { double re, im; } cplx;

static cplx clog_cplx(cplx z) {
    double r = hypot(z.re, z.im);
    double theta = atan2(z.im, z.re);
    return (cplx){log(r), theta};
}

int main(void) {
    double acc = 0.0;
    for (int i = 1; i <= 500000; ++i) {
        cplx z = {0.1 * i, 0.2 * (i % 10)};
        cplx l = clog_cplx(z);
        acc += l.re + 0.1 * l.im;
    }
    printf("%.13e\n", acc);
    return 0;
}
