#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double fun(double x0) {
	double x = x0;
	double i = 0.0;
	int tmp = i < 10.0;
	while (tmp) {
		double x_1 = x - ((((x - (pow(x, 3.0) / 6.0)) + (pow(x, 5.0) / 120.0)) + (pow(x, 7.0) / 5040.0)) / (((1.0 - ((x * x) / 2.0)) + (pow(x, 4.0) / 24.0)) + (pow(x, 6.0) / 720.0)));
		double i_2 = i + 1.0;
		x = x_1;
		i = i_2;
		tmp = i < 10.0;
	}
	return x;
}

static inline uint64_t lcg_next(uint64_t *state) {
    *state = (*state * 6364136223846793005ULL) + 1442695040888963407ULL;
    return *state;
}

static double bench_fun(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1ULL;
    double acc = 0.0L;
    double x0_base = 0.2L;
    for (uint64_t i = 0; i < iters; ++i) {
        x0_base = x0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        double r = fun((double)x0_base);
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
