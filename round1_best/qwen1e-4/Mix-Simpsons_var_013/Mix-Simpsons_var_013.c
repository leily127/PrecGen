#include <math.h>
#include <stdio.h>

#define ITERS 1

// Using double for less sensitive computations with mixed precision
double fun(double x)
{
    double pi = acos(-1.0);
    double result;
    result = sin(pi * x);
    return result;
}

int main(int argc, char **argv)
{
    int l;
    const int n = 1000000;
    double a, b, h;
    double s1;
    double x;
    // MIXED_PRECISION_CANDIDATE: Use double arithmetic in loop index simulation to mimic reduced precision in non-critical path
    double fx;  // Floating-point approximation of x for perturbation analysis
    double fuzz_double = 1e-7;

    for (l = 0; l < ITERS; l++)
    {
        a = 0.0;
        b = 1.0;
        h = (b - a) / (2.0 * n);
        s1 = 0.0;
        x = a;
        s1 = fun(x);

        fx = (float)x;

    L100:
        x = x + h;
        fx += (float)h;
        s1 = s1 + 4.0 * fun(x);
        x = x + h;
        fx += (float)h;

        // Use lower precision comparison to test robustness
        if (fx + fuzz_double >= (float)b)
            goto L110;

        s1 = s1 + 2.0 * fun(x);
        goto L100;

    L110:
        s1 = s1 + fun(x);
    }

    // Final result computed in double, printed via double for consistency
    printf("%.16e\n", h * s1 / 3.0);
    return 0;
}