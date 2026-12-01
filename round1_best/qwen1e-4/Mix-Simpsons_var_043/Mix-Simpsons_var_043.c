#include <math.h>
#include <stdio.h>

#define ITERS 1

// Using double for function evaluation as it's less sensitive to precision here
double fun(double x) {
    const double pi = 3.14159265358979323846; // MIXED_PRECISION_CANDIDATE
    return sin(pi * x);
}

int main(int argc, char **argv)
{
    int l;
    const int n = 1000000;
    double a, b, h, s1, x; // Keep integration variables in double for accuracy
    double fx;               // Temporary function value in single precision
    double fuzz = 1e-13;    // Adjusted fuzz for double precision comparison

    for (l = 0; l < ITERS; l++) {
        a = 0.0;
        b = 1.0;
        h = (b - a) / (2.0 * n);
        s1 = 0.0;
        x = a;

        // First point
        fx = fun((float)x); // MIXED_PRECISION_CANDIDATE
        s1 += fx;

        // Unroll loop slightly and avoid goto
        while (1) {
            x += h;
            fx = fun((float)x); // MIXED_PRECISION_CANDIDATE
            s1 += 4.0 * fx;

            x += h;
            if (x + fuzz >= b) break;

            fx = fun((float)x); // MIXED_PRECISION_CANDIDATE
            s1 += 2.0 * fx;
        }

        // Last point
        fx = fun((float)x); // MIXED_PRECISION_CANDIDATE
        s1 += fx;
    }

    printf("%.16e\n", h * s1 / 3.0);
    return 0;
}