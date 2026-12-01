#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double fun(double t0, double w0, double N) {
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
    *state = (*state * 6364136223846793005ULL) + 1442695040888963407ULL;
    return *state;
}

static double bench_fun(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1ULL;
    double acc = 0.0L;
    double t0_base = 0.2L;
    double w0_base = 0.5L;
    double N_base = 10.0L;
    for (uint64_t i = 0; i < iters; ++i) {
        t0_base = t0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        w0_base = w0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        N_base = N_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        double r = fun((double)t0_base, (double)w0_base, (double)N_base);
        acc += (double)r;
    }
    return acc;
}

int main(void) {
    uint64_t iters = 1000ULL;
    uint64_t seed = 1ULL;
    double total = 0.0L;
    total += bench_fun(iters, seed + 556ULL);
    if (sizeof(total) == sizeof(float)) {
        printf("%.7f", total);
    } else {
        printf("%.15f", total);
    }
    return 0;
}
