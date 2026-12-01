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
        // MIXED_PRECISION_CANDIDATE: Use double for critical k1w computation
        double k1w = (-g / L) * sin((double)t);
        double k2t = w + (h / 2.0f) * (float)k1w;
        double t_1 = t + h * k2t;
        // MIXED_PRECISION_CANDIDATE: Use double for intermediate sine result
        double k2w = (-g / L) * sin((double)(t + (h / 2.0f) * w));
        double w_2 = w + h * (float)k2w;
        t = t_1;
        w = w_2;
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
        result = ex0(t0, w0, N);
    }
    printf("%.13e\n", (double)result);
    return 0;
}