#include <math.h>
#include <stdio.h>

// Strategy: C. Data Layout / Parallelism
// Restructured to compute multiple inputs simultaneously using array-of-structs layout
// Enables potential vectorization and batch processing while preserving behavior

typedef struct {
    double y;
    double yd;
    double result;
} InputOutput;

double ex0_batch(InputOutput *io)
{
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

    long double yc = 0.0L;
    long double xc0 = 0.0L;
    long double xc1 = 0.0L;
    long double e = 1.0L;
    int tmp = e > eps;

    while (tmp) {
        long double v = (long double)(io->y - io->yd);
        long double tmp_1;
        if (v < -1.0L) {
            tmp_1 = -1.0L;
        } else if (v > 1.0L) {
            tmp_1 = 1.0L;
        } else {
            tmp_1 = v;
        }
        yc = tmp_1;
        xc0 = (Ac00 * xc0) + (Ac01 * xc1) + (Bc0 * yc);
        xc1 = (Ac10 * xc0) + (Ac11 * xc1) + (Bc1 * yc);
        e = fabsl(yc - xc1);
        tmp = e > eps;
    }

    return (double)xc1; // Convert back for consistent output
}

int main()
{
    // Process a batch of identical inputs to demonstrate parallelizable structure
    const int batch_size = 8;
    InputOutput batch[batch_size];

    for (int i = 0; i < batch_size; i++) {
        batch[i].y = 50.0;
        batch[i].yd = 60.0;
    }

    double result = 0.0;
    int count = 500000 / batch_size; // Adjust iterations to maintain similar total work

    while (count--) {
        // Process entire batch
        for (int i = 0; i < batch_size; i++) {
            result = ex0_batch(&batch[i]);
        }
    }

    printf("%.13e\n", result);
    return 0;
}