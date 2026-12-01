#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double ex35(double t0, double w0, double N) {
    double h = 0.01;
    double L = 2.0;
    double m = 1.5;
    double g = 9.80665;
    double t = t0;
    double w = w0;
    double n = 0.0;
    int tmp = n < N;
    while (tmp) {
        double k1w = (-g / L) * sin(t);
        double k2t = w + ((h / 2.0) * k1w);
        double t_1 = t + (h * k2t);
        double k2w = (-g / L) * sin((t + ((h / 2.0) * w)));
        double w_2 = w + (h * k2w);
        double n_3 = n + 1.0;
        t = t_1;
        w = w_2;
        n = n_3;
        tmp = n < N;
    }
return t;
}

static inline uint64_t lcg_next(uint64_t *state) {
    *state = (*state * 6364136223846793005UL) + 1442695040888963407UL;
    return *state;
}
static double bench_ex35(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1UL;
    double acc = 0.0;
    double t0_base = 0.2;
    double w0_base = 0.5;
    double N_base = 10.0;
    for (uint64_t i = 0; i < iters; ++i) {
        t0_base = t0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        w0_base = w0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        N_base = N_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7);
        double t0_v = t0_base;
        double w0_v = w0_base;
        double N_v = N_base;
        double r = ex35((double)t0_v, (double)w0_v, (double)N_v);
        acc += (double)r;
    }
return acc;
}

int main(void) {
    uint64_t iters = 1000ULL;
    uint64_t seed = 1UL;
    double total = 0.0;
    total += bench_ex35(iters, seed + 1UL);
    if (sizeof(total) == sizeof(float)) {
        printf("%.7f", total);
    } else {
        printf("%.15f", total);
    }
    return 0;
}
