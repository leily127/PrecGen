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
        // MIXED_PRECISION_CANDIDATE: Use double for intermediate calculations to reduce error accumulation.
        double k1w = (-g / L) * sin((double)t);
        double k2t = w + (h / 2.0f) * (float)k1w;
        double t_1 = t + h * (float)k2t;
        double k2w = (-g / L) * sin((double)(t + (h / 2.0f) * w));
        double w_2 = w + h * (float)k2w;
        t = t_1;
        w = w_2;
        n++;
    }
    return t;
}

int main()
{
    const double t0 = 0.0;
    const double w0 = 1.0;
    const int N = 1000;
    double result = 0.0;
    const int count = 20000;
    int i = 0;
    while (i < count)
    {
        result = ex0_mixed(t0, w0, N);
        i++;
    }
    printf("%.13e\n", (double)result);
    return 0;
}