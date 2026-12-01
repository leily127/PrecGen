#include <math.h>
#include <stdio.h>

double ex0(double t0, double w0, int N)
{
    double h = 0.01;
    double L = 2.0;
    double g = 9.80665;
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

int main()
{
    double t0 = 0.0;
    double w0 = 1.0;
    int N = 1000;
    double result = 0.0;
    int count = 20000;
    while (count--)
    {
        result += (double)ex0(t0, w0, N); // MIXED_PRECISION_CANDIDATE
    }
    printf("%.13e\n", result / (double)count);
    return 0;
}