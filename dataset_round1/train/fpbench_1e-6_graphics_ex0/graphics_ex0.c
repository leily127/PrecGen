#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double fun(double a, double b, double c, double d) {
    return sqrt((pow((a + d), 2.0) + pow((b - c), 2.0))) - sqrt((pow((a - d), 2.0) + pow((b + c), 2.0)));
}

static inline uint64_t lcg_next(uint64_t *state) {
    *state = (*state * 6364136223846793005UL) + 1442695040888963407UL;
    return *state;
}
static double bench_fun(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1UL;
    double acc = 0.0;
    double a_base = 0.2;
    double b_base = 0.5;
    double c_base = 0.8;
    double d_base = 1.1;
    for (uint64_t i = 0; i < iters; ++i) {
        a_base = a_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        b_base = b_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        c_base = c_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        d_base = d_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        double a_v = a_base;
        double b_v = b_base;
        double c_v = c_base;
        double d_v = d_base;
        double r = fun((double)a_v, (double)b_v, (double)c_v, (double)d_v);
        acc += (double)r;
    }
    return acc;
}

int main(void) {
    uint64_t iters = 500000ULL;
    uint64_t seed = 1UL;
    double total = 0.0;
    total += bench_fun(iters, seed + 4UL);
    if (sizeof(total) == sizeof(float)) {
        printf("%.7f", total);
    } else {
        printf("%.15f", total);
    }
    return 0;
}
