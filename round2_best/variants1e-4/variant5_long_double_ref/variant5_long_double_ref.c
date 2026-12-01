#include <math.h>
#include <stdio.h>

/* Variant 5: long double reference for lead-lag iteration. */

static long double simulate(long double y, long double yd) {
    long double eps = 0.01L;
    long double Ac00 = 0.499L;
    long double Ac01 = -0.05L;
    long double Ac10 = 0.01L;
    long double Ac11 = 1.0L;
    long double Bc0 = 1.0L;
    long double Cc0 = 564.48L;
    long double xc0 = 0.0L, xc1 = 0.0L;
    long double e = 1.0L;
    while (e > eps) {
        long double v = y - yd;
        long double yc = fmaxl(-1.0L, fminl(1.0L, v));
        xc0 = (Ac00 * xc0) + ((Ac01 * xc1) + (Bc0 * yc));
        xc1 = (Ac10 * xc0) + ((Ac11 * xc1));
        e = fabsl((yc - xc1));
    }
    long double yc_out = Cc0 * xc0;
    return yc_out;
}

int main(void) {
    long double acc = 0.0L;
    for (int i = 0; i < 200000; ++i) acc += simulate(50.0L, 60.0L);
    printf("%.13Le\n", acc);
    return 0;
}
