#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double fun(int64_t n) {
	double dppi = (double) M_PI;
	double h = dppi / ((double) n);
	double t1 = 0.0;
	double t2 = 0.0;
	double s1 = 0.0;
	double t1_1 = t1;
	int64_t tmp = 1;
	int64_t i = tmp;
	int tmp_2 = i <= n;
	while (tmp_2) {
		double x = ((double) i) * h;
		float tmp_3 = 1.0f;
		float d1 = tmp_3;
		double t1_4 = x;
		int64_t tmp_5 = 1;
		int64_t k = tmp_5;
		int tmp_6 = k <= 5.0;
		while (tmp_6) {
			float tmp_7 = d1 * 2.0f;
			d1 = tmp_7;
			t1_4 = t1_4 + (sin((((double) d1) * x)) / ((double) d1));
			int64_t tmp_8 = k + 1;
			k = tmp_8;
			tmp_6 = k <= 5.0;
		}
		t2 = t1_4;
		double s0 = sqrt(((h * h) + ((t2 - t1_1) * (t2 - t1_1))));
		double tmp_9 = ((double) s1) + ((double) s0);
		s1 = tmp_9;
		t1_1 = t2;
		int64_t tmp_10 = i + 1;
		i = tmp_10;
		tmp_2 = i <= n;
	}
	return s1;
}

static inline uint64_t lcg_next(uint64_t *state) {
    *state = (*state * 6364136223846793005ULL) + 1442695040888963407ULL;
    return *state;
}

static double bench_fun(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1ULL;
    double acc = 0.0L;
    double n_base = 10.0L;
    for (uint64_t i = 0; i < iters; ++i) {
        n_base = n_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        double r = fun((double)n_base);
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
