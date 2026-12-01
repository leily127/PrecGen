#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0

double fun(double x0, double y0, double z0, double vx0, double vy0, double vz0) {
	double dt = 0.1;
	double solarMass = 39.47841760435743;
	double x = x0;
	double y = y0;
	double z = z0;
	double vx = vx0;
	double vy = vy0;
	double vz = vz0;
	double i = 0.0;
	int tmp = i < 100.0;
	while (tmp) {
		double distance = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag = dt / ((distance * distance) * distance);
		double vxNew = vx - ((x * solarMass) * mag);
		double x_1 = x + (dt * vxNew);
		double distance_2 = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag_3 = dt / ((distance_2 * distance_2) * distance_2);
		double vyNew = vy - ((y * solarMass) * mag_3);
		double y_4 = y + (dt * vyNew);
		double distance_5 = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag_6 = dt / ((distance_5 * distance_5) * distance_5);
		double vzNew = vz - ((z * solarMass) * mag_6);
		double z_7 = z + (dt * vzNew);
		double distance_8 = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag_9 = dt / ((distance_8 * distance_8) * distance_8);
		double vx_10 = vx - ((x * solarMass) * mag_9);
		double distance_11 = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag_12 = dt / ((distance_11 * distance_11) * distance_11);
		double vy_13 = vy - ((y * solarMass) * mag_12);
		double distance_14 = sqrt((((x * x) + (y * y)) + (z * z)));
		double mag_15 = dt / ((distance_14 * distance_14) * distance_14);
		double vz_16 = vz - ((z * solarMass) * mag_15);
		double i_17 = i + 1.0;
		x = x_1;
		y = y_4;
		z = z_7;
		vx = vx_10;
		vy = vy_13;
		vz = vz_16;
		i = i_17;
		tmp = i < 100.0;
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
    double y0_base = 0.5L;
    double z0_base = 0.8L;
    double vx0_base = 1.1L;
    double vy0_base = 1.4L;
    double vz0_base = 1.7L;
    for (uint64_t i = 0; i < iters; ++i) {
        x0_base = x0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        y0_base = y0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        z0_base = z0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        vx0_base = vx0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        vy0_base = vy0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        vz0_base = vz0_base + ((double)((int)(lcg_next(&rng) >> 33) - 1024) * 1.0e-7L);
        double r = fun((double)x0_base, (double)y0_base, (double)z0_base, (double)vx0_base, (double)vy0_base, (double)vz0_base);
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
