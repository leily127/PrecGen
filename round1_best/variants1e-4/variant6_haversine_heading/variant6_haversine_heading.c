#include <math.h>
#include <stdio.h>

/* Variant 6: Compute forward azimuth via heading formula using haversine intermediate. */

static double azimuth_haversine(double lat1, double lat2, double lon1, double lon2) {
    double dLon = lon2 - lon1;
    double y = sin(dLon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dLon);
    double heading = atan2(y, x);
    return heading;
}

int main(void) {
    double lat1 = 0.9, lon1 = -0.5, lat2 = 1.0, lon2 = -0.4;
    double acc = 0.0;
    for (int i = 0; i < 4000000; ++i) {
        acc += azimuth_haversine(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
