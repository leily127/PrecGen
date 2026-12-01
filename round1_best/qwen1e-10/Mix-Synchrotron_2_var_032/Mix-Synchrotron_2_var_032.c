#include <math.h>
#include <stdio.h>

struct cheb_series_struct {
    double *c; // coefficients
    int order;
    double a;
    double b;
};
typedef struct cheb_series_struct cheb_series;

static double synchrotron1_data[13] = {
    30.364682982501076, 17.079395277408394, 4.560132133545072, 0.54928124673041997,
    0.372976075069301172e-01, 0.161362430201041242e-02, 0.481916772120371e-04, 0.10512425288938e-05,
    0.174638504670e-07, 0.22815486544e-09, 0.240443082e-11, 0.2086588e-13, 0.15167e-15f
};
static cheb_series synchrotron1_cs = {synchrotron1_data, 12, -1.0, 1.0f};

static inline void cheb_eval(const cheb_series *cs, const double x, double *val) {
    int j;
    double d = 0.0;
    double dd = 0.0;
    double y = (2.0 * x - cs->a - cs->b) / (cs->b - cs->a);
    double y2 = 2.0 * y;

    for (j = cs->order; j >= 1; j--) {
        double temp = d;
        d = y2 * d - dd + cs->c[j];
        dd = temp;
    }

    d = y * d - dd + 0.5 * cs->c[0];
    *val = d;
}

double compute_synchrotron_1(double x) {
    if (x < 0.0f) return NAN;
    if (x <= 4.0f) {
        double t = x * x / 8.0 + 1.0;
        double val;
        cheb_eval(&synchrotron1_cs, t, &val);
        return val;
    }
    return 0.0; // Simplified large-x case
}

int main() {
    double x = 2.0;
    double result = 0.0;
    int count = 1000000;
    while (count--) {
        result += compute_synchrotron_1(x);
    }
    printf("%.13e\n", (double)result);
    return 0;
}