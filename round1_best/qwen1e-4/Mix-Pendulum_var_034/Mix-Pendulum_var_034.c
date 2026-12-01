#include <math.h>
#include <stdio.h>

double ex0_mixed(double t0, double w0, int N)
{
    const double h = 0.01;
    const double L = 2.0;
    const double g = 9.80665;
    double t = t0;
    double w = w0;
    int n = 0;
    while (n < N)
    {
        double k1w = (-g / L) * sin(t); // MIXED_PRECISION_CANDIDATE
        double k2t = w + (h / 2.0f) * k1w; // MIXED_PRECISION_CANDIDATE
        double t_1 = t + h * k2t; // MIXED_PRECISION_CANDIDATE
        double k2w = (-g / L) * sin(t + (h / 2.0f) * w); // MIXED_PRECISION_CANDIDATE
        double w_2 = w + h * k2w; // MIXED_PRECISION_CANDIDATE
        t = t_1;
        w = w_2;
        n++;
    }
    return t;
}

int main()
{
    double t0 = 0.0;
    double w0 = 1.0;
    int N = 1000;
    double result = 0.0;
    int count = 20000;
    while (count--)
    {
        result = ex0_mixed(t0, w0, N);
    }
    printf("%.13e\n", (double)result);
    return 0;
}