#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized implementation computing multiple great circle azimuths simultaneously
void ex0_vectorized(const double* lats1, const double* lats2, const double* lons1, const double* lons2, 
                   double* results, int n)
{
    for (int i = 0; i < n; i++) {
        double dLon = lons2[i] - lons1[i];
        double s_lat1 = sin(lats1[i]);
        double c_lat1 = cos(lats1[i]);
        double s_lat2 = sin(lats2[i]);
        double c_lat2 = cos(lats2[i]);
        double s_dLon = sin(dLon);
        double c_dLon = cos(dLon);
        results[i] = atan((c_lat2 * s_dLon) / ((c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon)));
    }
}

int main(int argc, char **argv)
{
    // Process multiple city pairs in batch to improve throughput
    const int batch_size = 8;
    double lats1[8] = {40.7128 * M_PI / 180.0, 51.5074 * M_PI / 180.0, 35.6895 * M_PI / 180.0, 48.8566 * M_PI / 180.0,
                       39.9042 * M_PI / 180.0, 35.6762 * M_PI / 180.0, 55.7558 * M_PI / 180.0, 41.9028 * M_PI / 180.0};
    double lons1[8] = {-74.0060 * M_PI / 180.0, -0.1278 * M_PI / 180.0, 139.6917 * M_PI / 180.0, 2.3522 * M_PI / 180.0,
                       116.4074 * M_PI / 180.0, 139.6700 * M_PI / 180.0, 37.6173 * M_PI / 180.0, 12.4964 * M_PI / 180.0};
    double lats2[8] = {34.0522 * M_PI / 180.0, 40.7128 * M_PI / 180.0, 40.7128 * M_PI / 180.0, 40.7128 * M_PI / 180.0,
                       40.7128 * M_PI / 180.0, 34.0522 * M_PI / 180.0, 40.7128 * M_PI / 180.0, 34.0522 * M_PI / 180.0};
    double lons2[8] = {-118.2437 * M_PI / 180.0, -74.0060 * M_PI / 180.0, -74.0060 * M_PI / 180.0, -74.0060 * M_PI / 180.0,
                       -74.0060 * M_PI / 180.0, -118.2437 * M_PI / 180.0, -74.0060 * M_PI / 180.0, -118.2437 * M_PI / 180.0};
    double results[8];
    
    int iterations = 10000000 / 8; // Equivalent workload to original
    while (iterations--) {
        ex0_vectorized(lats1, lats2, lons1, lons2, results, 8);
    }
    
    // Print the first result to match original behavior
    printf("%.13e\n", results[0]);
    return 0;
}