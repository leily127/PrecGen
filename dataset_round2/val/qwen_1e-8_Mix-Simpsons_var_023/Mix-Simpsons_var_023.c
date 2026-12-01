#include <math.h>
#include <stdio.h>

#define ITERS 1

// Using double for function evaluation where precision demands are lower
double fun_float(double x)
{
    const double pi = 3.14159265358979323846; // Approximation of pi as float
    return sin(pi * x); // MIXED_PRECISION_CANDIDATE: Use single-precision trig
}

int main(int argc, char **argv)
{
    int l;
    const int n = 1000000;
    
    // Critical accumulator and interval control in double
    double a = 0.0;
    double b = 1.0;
    double h = (b - a) / (2.0 * n);
    double s1 = 0.0;
    double x = a;
    
    // Fuzz remains small but compatible with double arithmetic
    double fuzz = 1e-12;

    for (l = 0; l < ITERS; l++)
    {
        x = a;
        s1 = (double)fun_float((float)x); // Convert to double for eval, back to double

    L100:
        x = x + h;
        s1 = s1 + 4.0 * (double)fun_float((float)x);
        x = x + h;
        if (x + fuzz >= b)
            goto L110;
        s1 = s1 + 2.0 * (double)fun_float((float)x);
        goto L100;

    L110:
        s1 = s1 + (double)fun_float((float)x);
    }

    printf("%.16e\n", h * s1 / 3.0);
    return 0;
}