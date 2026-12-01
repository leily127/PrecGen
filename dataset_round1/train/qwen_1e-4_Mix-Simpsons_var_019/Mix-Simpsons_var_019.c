#include <math.h>
#include <stdio.h>

#define ITERS 1

// Using mixed-precision: double for less sensitive computations, double for accumulation
double fun(double x)
{
    double pi = acos(-1.0);
    return sin(pi * x);
}

int main(int argc, char **argv)
{
    int l;
    const int n = 1000000;
    double a;           // MIXED_PRECISION_CANDIDATE: use double for input range
    double b;           // MIXED_PRECISION_CANDIDATE
    double h;           // MIXED_PRECISION_CANDIDATE
    double s1;         // Keep high precision for accumulation to avoid loss in summation
    double x;          // Promote x to double to match function and reduce error propagation
    double fuzz = 1e-7; // Single precision fuzz

    for (l = 0; l < ITERS; l++)
    {
        a = 0.0;
        b = 1.0;
        h = (b - a) / (2.0 * n);
        s1 = 0.0;
        x = a;
        s1 = fun(x);

    L100:
        x = x + h;
        s1 = s1 + 4.0 * fun(x);
        x = x + h;
        if (x + fuzz >= b)
            goto L110;
        s1 = s1 + 2.0 * fun(x);
        goto L100;

    L110:
        s1 = s1 + fun(x);
    }

    printf("%.16e\n", (double)h * s1 / 3.0);
    return 0;
}