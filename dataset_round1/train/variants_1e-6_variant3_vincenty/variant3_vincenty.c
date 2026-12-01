#include <math.h>
#include <stdio.h>

/* Variant 3: Vincenty forward azimuth for WGS84 ellipsoid. */

static double vincenty_azimuth(double lat1, double lat2, double lon1, double lon2) {
    const double a = 6378137.0;
    const double f = 1.0 / 298.257223563;
    const double b = a * (1.0 - f);
    double U1 = atan((1.0 - f) * tan(lat1));
    double U2 = atan((1.0 - f) * tan(lat2));
    double L = lon2 - lon1;
    double lambda = L;
    double sinU1 = sin(U1), cosU1 = cos(U1);
    double sinU2 = sin(U2), cosU2 = cos(U2);
    for (int iter = 0; iter < 20; ++iter) {
        double sinLambda = sin(lambda);
        double cosLambda = cos(lambda);
        double sinSigma = sqrt((cosU2 * sinLambda) * (cosU2 * sinLambda) +
                               (cosU1 * sinU2 - sinU1 * cosU2 * cosLambda) *
                               (cosU1 * sinU2 - sinU1 * cosU2 * cosLambda));
        if (sinSigma == 0.0) return 0.0;
        double cosSigma = sinU1 * sinU2 + cosU1 * cosU2 * cosLambda;
        double sigma = atan2(sinSigma, cosSigma);
        double sinAlpha = cosU1 * cosU2 * sinLambda / sinSigma;
        double cos2Alpha = 1.0 - sinAlpha * sinAlpha;
        double cos2SigmaM = cosSigma - 2.0 * sinU1 * sinU2 / cos2Alpha;
        double C = f / 16.0 * cos2Alpha * (4.0 + f * (4.0 - 3.0 * cos2Alpha));
        double lambdaPrev = lambda;
        lambda = L + (1.0 - C) * f * sinAlpha *
                 (sigma + C * sinSigma * (cos2SigmaM + C * cosSigma *
                 (-1.0 + 2.0 * cos2SigmaM * cos2SigmaM)));
        if (fabs(lambda - lambdaPrev) < 1e-12) break;
    }
    double sinLambda = sin(lambda);
    double cosLambda = cos(lambda);
    double y = cosU2 * sinLambda;
    double x = cosU1 * sinU2 - sinU1 * cosU2 * cosLambda;
    return atan2(y, x);
}

int main(void) {
    double lat1 = 0.7102, lon1 = -1.2916;
    double lat2 = 0.5943, lon2 = -2.0637;
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        acc += vincenty_azimuth(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", acc);
    return 0;
}
