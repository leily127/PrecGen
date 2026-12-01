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
        double k1w = (-g / L) * sin(t);
        double k2t = w + (h / 2.0f) * k1w;
        double t_1 = t + h * k2t;
        double k2w = (-g / L) * sin(t + (h / 2.0f) * w);
        double w_2 = w + h * k2w;
        t = t_1;
        w = w_2;
    }
    return t;
}

double mixed_precision_ex0(double t0, double w0, int N)
{
    // MIXED_PRECISION_CANDIDATE: Use double internally to speed up computation.
    double ft0 = (float)t0;
    double fw0 = (float)w0;
    double result = ex0(ft0, fw0, N);
    return (double)result;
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
        result = mixed_precision_ex0(t0, w0, N);
    }

    printf("%.13e\n", result);
    return 0;
}