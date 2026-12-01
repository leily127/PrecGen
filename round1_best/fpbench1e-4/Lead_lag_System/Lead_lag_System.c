#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

float fun(float y, float yd) {
	float eps = 0.01f;
	float Dc = -1280.0f;
	float Ac00 = 0.499f;
	float Ac01 = -0.05f;
	float Ac10 = 0.01f;
	float Ac11 = 1.0f;
	float Bc0 = 1.0f;
	float Bc1 = 0.0f;
	float Cc0 = 564.48f;
	float Cc1 = 0.0f;
	float yc = 0.0f;
	float u = 0.0f;
	float xc0 = 0.0f;
	float xc1 = 0.0f;
	float i = 0.0f;
	float e = 1.0f;
	int tmp = e > eps;
	while (tmp) {
		float v = y - yd;
		float tmp_1;
		if (v < -1.0f) {
			tmp_1 = -1.0f;
		} else if (1.0f < v) {
			tmp_1 = 1.0f;
		} else {
			tmp_1 = v;
		}
		yc = tmp_1;
		u = (Cc0 * xc0) + ((Cc1 * xc1) + (Dc * yc));
		xc0 = (Ac00 * xc0) + ((Ac01 * xc1) + (Bc0 * yc));
		xc1 = (Ac10 * xc0) + ((Ac11 * xc1) + (Bc1 * yc));
		i = i + 1.0f;
		e = fabsf((yc - xc1));
		tmp = e > eps;
	}
	return xc1;
}

static inline uint64_t lcg_next(uint64_t *state) {
    *state = (*state * 6364136223846793005ULL) + 1442695040888963407ULL;
    return *state;
}

static double bench_fun(uint64_t iters, uint64_t seed) {
    uint64_t rng = seed ? seed : 1ULL;
    double acc = 0.0L;
    double y_base = 0.2L;
    double yd_base = 0.5L;
    for (uint64_t i = 0; i < iters; ++i) {
        y_base = y_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        yd_base = yd_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        float r = fun((float)y_base, (float)yd_base);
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
