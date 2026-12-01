#include <math.h>
#include <stdio.h>

/* Variant 7: Batch phasor evaluation for multiple component sets. */

static double ic_phasor(double t, double R, double f, double L, double Vmax) {
    double w = 2.0 * M_PI * f;
    double Zr = R;
    double Zi = w * L;
    double denom = Zr * Zr + Zi * Zi;
    double Ir = Vmax * Zr / denom;
    double Ii = -Vmax * Zi / denom;
    double Im = sqrt(Ir * Ir + Ii * Ii);
    double theta = atan2(Ii, Ir);
    return Im * cos(w * t + theta);
}

int main(void) {
    double params[4][4] = {
        {10.0, 50.0, 0.1, 220.0},
        {8.0, 60.0, 0.08, 230.0},
        {12.0, 40.0, 0.12, 210.0},
        {15.0, 30.0, 0.2, 200.0}
    };
    double acc = 0.0;
    for (int n = 0; n < 200000; ++n) {
        for (int i = 0; i < 4; ++i) {
            acc += ic_phasor(0.01, params[i][1], params[i][0], params[i][2], params[i][3]);
        }
    }
    printf("%.13e\n", acc);
    return 0;
}
