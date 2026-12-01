#include <math.h>
#include <stdio.h>

/* Variant 5: Small-angle planar approximation azimuth. */

static double azimuth_small(double lat1, double lat2, double lon1, double lon2) {
    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;
    return atan2(dlon * cos(lat1), dlat);
}

int main(void) {
    double lat1 = 0.1, lat2 = 0.1001, lon1 = 1.0, lon2 = 1.0003;
    double acc = 0.0;
    for (int i = 0; i < 5000000; ++i) {
        acc += azimuth_small(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
