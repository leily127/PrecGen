#include <math.h>
#include <stdio.h>

#define N 1000000

static const double synchrotron_coeffs[13] = {
    30.364682982501076273,
    17.079395277408394574,
    4.560132133545072889,
    0.549281246730419979,
    0.372976075069301172e-01,
    0.161362430201041242e-02,
    0.481916772120371e-04,
    0.10512425288938e-05,
    0.174638504670e-07,
    0.22815486544e-09,
    0.240443082e-11,
    0.2086588e-13,
    0.15167e-15};

double power_series(double x) {
    double sum = 0.0;
    double term = 1.0;
    for (int i = 0; i < 13; ++i) {
        sum += term * synchrotron_coeffs[i];
        term *= x; // MIXED_PRECISION_CANDIDATE
    }
    return sum;
}

double asymptotic_series(double x) {
    double sum = 0.0;
    double factor = exp(-x);
    for (int k = 1; k <= 5; ++k) {
        sum += factor / (x + k); // MIXED_PRECISION_CANDIDATE
        factor *= exp(-1);
    }
    return sqrt(x) * sum;
}

double compute_synchrotron(double x) {
    if (x < 1e-10) {
        return power_series(x);
    } else {
        return asymptotic_series(x);
    }
}

int main() {
    double x = 2.0;
    double result = 0.0;

    for (int i = 0; i < N; ++i) {
        result = compute_synchrotron(x);
    }

    printf("%.13e\n", result);
    return 0;
}