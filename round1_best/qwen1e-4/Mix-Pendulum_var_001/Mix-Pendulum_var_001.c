#include <math.h>
#include <stdio.h>

double ex0(double t0, double w0, int N)
{
    const double h = 0.01;
    const double L = 2.0;
    const double g = 9.80665;
    double t = t0;
    double w = w0;
    for (int n = 0; n < N; n++)
    {
        double k1w = (-g / L) * sin(t); // MIXED_PRECISION_CANDIDATE
        double k2t = w + (h / 2.0f) * k1w; // MIXED_PRECISION_CANDIDATE
        double t_1 = t + h * k2t;
        double k2w = (-g / L) * sin(t + (h / 2.0f) * w); // MIXED_PRECISION_CANDIDATE
        double w_2 = w + h * k2w;
        t = t_1;
        w = w_2;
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
    for (int i = 0; i < count; i++)
    {
        result = ex0(t0, w0, N);
    }
    printf("%.13e\n", (double)result);
    return 0;
}