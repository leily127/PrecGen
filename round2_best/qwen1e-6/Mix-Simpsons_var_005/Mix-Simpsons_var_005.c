#include <math.h>
#include <stdio.h>

#define ITERS 1

// Algorithm Replacement: Replaced Simpson's rule with Gauss-Legendre quadrature (B)
// Using 4-point Gauss-Legendre for higher accuracy per function evaluation
void gauss_legendre_nodes_weights_4pt(double a, double b, double x[4], double w[4]) {
    const double sqrt15 = sqrt(15.0);
    const double t1 = -sqrt(3.0/7.0 - 2.0/7.0*sqrt(6.0/5.0));
    const double t2 = -sqrt(3.0/7.0 + 2.0/7.0*sqrt(6.0/5.0));
    const double t3 = sqrt(3.0/7.0 + 2.0/7.0*sqrt(6.0/5.0));
    const double t4 = sqrt(3.0/7.0 - 2.0/7.0*sqrt(6.0/5.0));
    
    const double w1 = (18.0 + sqrt(30.0)) / 36.0;
    const double w2 = (18.0 - sqrt(30.0)) / 36.0;
    const double w3 = (18.0 - sqrt(30.0)) / 36.0;
    const double w4 = (18.0 + sqrt(30.0)) / 36.0;

    double c1 = (b - a) / 2.0;
    double c2 = (a + b) / 2.0;

    x[0] = c1 * t1 + c2; w[0] = c1 * w1;
    x[1] = c1 * t2 + c2; w[1] = c1 * w2;
    x[2] = c1 * t3 + c2; w[2] = c1 * w3;
    x[3] = c1 * t4 + c2; w[3] = c1 * w4;
}

double fun(double x) {
    const double pi = 3.14159265358979323846;
    return sin(pi * x);
}

int main(int argc, char **argv) {
    int l;
    const int n = 1000000;  // Number of subintervals for composite rule
    double a = 0.0, b = 1.0;
    double total_integral = 0.0;

    // Precompute nodes and weights for 4-point GL on [0,1]
    double x_local[4], w_local[4];
    gauss_legendre_nodes_weights_4pt(0.0, 1.0, x_local, w_local);

    for (l = 0; l < ITERS; l++) {
        total_integral = 0.0;

        // Composite Gauss-Legendre over n subintervals
        for (int i = 0; i < n; i++) {
            double sub_a = a + (b - a) * i / n;
            double sub_b = a + (b - a) * (i + 1) / n;

            double x_scaled[4], w_scaled[4];
            gauss_legendre_nodes_weights_4pt(sub_a, sub_b, x_scaled, w_scaled);

            for (int j = 0; j < 4; j++) {
                total_integral += w_scaled[j] * fun(x_scaled[j]);
            }
        }
    }

    printf("%.16e\n", total_integral);
    return 0;
}