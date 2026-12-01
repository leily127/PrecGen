#include <math.h>
#include <stdio.h>

double ex0(double t0, double w0, double N)
{
    double h = 0.01;
    double L = 2.0;
    double g = 9.80665;
    double t = t0;
    double w = w0;
    double n = 0.0;
    while (n < N)
    {
        double k1w = (-g / L) * sin(t); // MIXED_PRECISION_CANDIDATE
        double k2t = w + (h / 2.0f) * k1w;
        double t_1 = t + h * k2t;
        double k2w = (-g / L) * sin(t + (h / 2.0f) * w); // MIXED_PRECISION_CANDIDATE
        double w_2 = w + h * k2w;
        t = t_1;
        w = w_2;
        n += 1.0;
    }
    return t;
}

int main()
{
    double t0 = 0.0;
    double w0 = 1.0;
    double N = 1000.0;
    double result = 0.0;
    int count = 20000;
    while (count--)
    {
        result = ex0(t0, w0, N);
    }
    printf("%.13e\n", (double)result);
    return 0;
}