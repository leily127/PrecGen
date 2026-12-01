#include <math.h>
#include <stdio.h>

/* Variant 9: Finite-difference sensitivity of azimuth to lon2. */

static double azimuth(double lat1, double lat2, double lon1, double lon2) {
    double dLon = lon2 - lon1;
    double y = sin(dLon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dLon);
    return atan2(y, x);
}

static double azimuth_dlon2(double lat1, double lat2, double lon1, double lon2) {
    double h = 1e-6;
    double f1 = azimuth(lat1, lat2, lon1, lon2 + h);
    double f0 = azimuth(lat1, lat2, lon1, lon2 - h);
    return (f1 - f0) / (2.0 * h);
}

int main(void) {
    double lat1 = 0.3, lon1 = -0.6, lat2 = 0.9, lon2 = 1.1;
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        acc += azimuth_dlon2(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
