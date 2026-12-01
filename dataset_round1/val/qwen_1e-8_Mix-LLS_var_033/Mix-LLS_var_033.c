#include <math.h>
#include <stdio.h>

// Strategy: C. Data Layout / Parallelism
// Restructured to compute multiple inputs simultaneously using array-of-structs layout
// Enables potential vectorization and batch processing

typedef struct {
    double y;
    double yd;
    double result;
} InputOutput;

void ex0_batch(InputOutput *io, int n) {
    const long double eps = 0.01L;
    const long double Dc = -1280.0L;
    const long double Ac00 = 0.499L;
    const long double Ac01 = -0.05L;
    const long double Ac10 = 0.01L;
    const long double Ac11 = 1.0L;
    const long double Bc0 = 1.0L;
    const long double Bc1 = 0.0L;
    const long double Cc0 = 564.48L;
    const long double Cc1 = 0.0L;

    // Temporary arrays for state variables to enable SIMD-friendly layout
    long double yc[1024];
    long double xc0[1024];
    long double xc1[1024];
    long double e[1024];
    int conv[1024];  // convergence flag

    // Initialize states
    for (int i = 0; i < n; i++) {
        yc[i] = 0.0L;
        xc0[i] = 0.0L;
        xc1[i] = 0.0L;
        e[i] = 1.0L;
        conv[i] = e[i] > eps;
    }

    // Fixed-point iteration until all converge or max iterations
    int max_iter = 100;
    while (max_iter-- && n > 0) {
        int all_converged = 1;
        for (int i = 0; i < n; i++) {
            if (!conv[i]) continue;

            long double v = (long double)io[i].y - (long double)io[i].yd;
            long double tmp_1;
            if (v < -1.0L) {
                tmp_1 = -1.0L;
            } else if (v > 1.0L) {
                tmp_1 = 1.0L;
            } else {
                tmp_1 = v;
            }
            yc[i] = tmp_1;
            long double old_xc0 = xc0[i];
            xc0[i] = (Ac00 * xc0[i]) + (Ac01 * xc1[i]) + (Bc0 * yc[i]);
            xc1[i] = (Ac10 * old_xc0) + (Ac11 * xc1[i]) + (Bc1 * yc[i]);
            e[i] = fabsl(yc[i] - xc1[i]);
            conv[i] = e[i] > eps;
            if (conv[i]) all_converged = 0;
        }
        if (all_converged) break;
    }

    // Write back results
    for (int i = 0; i < n; i++) {
        io[i].result = (double)xc1[i];
    }
}

int main() {
    const int batch_size = 1;
    InputOutput io[batch_size];

    // Setup input
    io[0].y = 50.0;
    io[0].yd = 60.0;

    double result = 0.0;
    int count = 500000;

    while (count--) {
        ex0_batch(io, batch_size);
        result = io[0].result;
    }

    printf("%.17Le\n", (long double)result);
    return 0;
}