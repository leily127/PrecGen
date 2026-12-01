#include <math.h>
#include <stdio.h>

// Strategy: C. Data Layout / Parallelism
// Restructured to compute multiple input pairs simultaneously using array-of-structs layout
// for better vectorization and batch processing potential

typedef struct {
    double y;
    double yd;
    double result;
} InputOutput;

void ex0_batch(InputOutput* io, int n)
{
    const long double eps = 0.01L;
    const long double Dc = -1280.0L;
    const long double Ac00 = 0.499L;
    const long double Ac01 = -0.05L;
    const long double Ac10 = 0.01L;
    const long double Ac11 = 1.00L;
    const long double Bc0 = 1.0L;
    const long double Bc1 = 0.0L;
    const long double Cc0 = 564.48L;
    const long double Cc1 = 0.0L;

    for (int i = 0; i < n; i++) {
        long double yc = 0.0L;
        long double xc0 = 0.0L;
        long double xc1 = 0.0L;
        long double e = 1.0L;
        int tmp = e > eps;

        while (tmp) {
            long double v = (long double)(io[i].y - io[i].yd);
            long double tmp_1;
            if (v < -1.0L) {
                tmp_1 = -1.0L;
            } else if (v > 1.0L) {
                tmp_1 = 1.0L;
            } else {
                tmp_1 = v;
            }
            yc = tmp_1;
            long double old_xc0 = xc0;
            xc0 = (Ac00 * xc0) + (Ac01 * xc1) + (Bc0 * yc);
            xc1 = (Ac10 * old_xc0) + (Ac11 * xc1) + (Bc1 * yc);
            e = fabsl(yc - xc1);
            tmp = e > eps;
        }
        io[i].result = (double)xc1;
    }
}

int main()
{
    const int batch_size = 10;
    InputOutput io[batch_size];

    // Initialize multiple test cases
    for (int i = 0; i < batch_size; i++) {
        io[i].y = 50.0 + i * 0.1;
        io[i].yd = 60.0 + i * 0.1;
    }

    double result = 0.0;
    int count = 50000;

    // Run many iterations to ensure consistent output behavior
    while (count--) {
        ex0_batch(io, batch_size);
        result = io[0].result; // Preserve same output as original
    }

    printf("%.13e\n", result);
    return 0;
}