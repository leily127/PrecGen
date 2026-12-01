#include <math.h>
#include <stdio.h>

#define ITERS 1

// Using double for function evaluation where high precision is less critical
double fun_float(double x)
{
    const double pi = 3.14159265358979323846; // Approximate pi in float
    return sin(pi * x); // MIXED_PRECISION_CANDIDATE: Use single-precision trig
}

int main(int argc, char **argv)
{
    int l;
    const int n = 1000000;
    double a, b, h, s1, x;
    double fuzz = 1e-12; // Adjusted for double-double comparison tolerance

    for (l = 0; l < ITERS; l++) {
        a = 0.0;
        b = 1.0;
        h = (b - a) / (2.0 * n);
        s1 = 0.0;
        x = a;

        // First point: f(a)
        s1 = (double)fun_float((float)x);

        while (1) {
            x += h;
            if (x >= b - fuzz) break;
            s1 += 4.0 * (double)fun_float((float)x); // Promote to double after double eval
            x += h;
            if (x >= b - fuzz) break;
            s1 += 2.0 * (double)fun_float((float)x);
        }

        // Last point: f(b)
        s1 += (double)fun_float((float)b);
    }

    // Final Simpson's rule result in double precision
    printf("%.16e\n", h * s1 / 3.0);
    return 0;
}