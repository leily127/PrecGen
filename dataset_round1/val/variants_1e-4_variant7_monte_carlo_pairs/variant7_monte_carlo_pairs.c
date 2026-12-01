#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Variant 7: Monte Carlo random points azimuth accumulation. */

static double rand01(void) { return rand() / (double)RAND_MAX; }

static double azimuth(double lat1, double lat2, double lon1, double lon2) {
    double dLon = lon2 - lon1;
    double y = sin(dLon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dLon);
    return atan2(y, x);
}

int main(void) {
    srand(42);
    double acc = 0.0;
    for (int i = 0; i < 200000; ++i) {
        double lat1 = (rand01() - 0.5) * M_PI;
        double lat2 = (rand01() - 0.5) * M_PI;
        double lon1 = (rand01() - 0.5) * 2.0 * M_PI;
        double lon2 = (rand01() - 0.5) * 2.0 * M_PI;
        acc += azimuth(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
