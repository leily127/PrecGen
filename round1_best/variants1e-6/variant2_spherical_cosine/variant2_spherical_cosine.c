#include <math.h>
#include <stdio.h>

/* Variant 2: Uses spherical law of cosines rearranged. */

static double azimuth_cos(double lat1, double lat2, double lon1, double lon2) {
    double dLon = lon2 - lon1;
    double num = sin(dLon) * cos(lat2);
    double den = sin(lat2) * cos(lat1) - cos(lat2) * sin(lat1) * cos(dLon);
    return atan(num / den);
}

int main(void) {
    double lat1 = 0.7, lat2 = 0.5, lon1 = -1.2, lon2 = 0.3;
    double acc = 0.0;
    for (int i = 0; i < 3000000; ++i) {
        acc += azimuth_cos(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
