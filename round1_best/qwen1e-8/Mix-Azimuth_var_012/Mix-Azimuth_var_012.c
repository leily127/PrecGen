#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized version computing multiple bearing calculations simultaneously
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
    // Define multiple city pairs to process in batch
    double lats1[] = {40.7128 * M_PI / 180.0, 51.5074 * M_PI / 180.0, 35.6895 * M_PI / 180.0};
    double lons1[] = {-74.0060 * M_PI / 180.0, -0.1278 * M_PI / 180.0, 139.6917 * M_PI / 180.0};
    double lats2[] = {34.0522 * M_PI / 180.0, 48.8566 * M_PI / 180.0, 40.7128 * M_PI / 180.0};
    double lons2[] = {-118.2437 * M_PI / 180.0, 2.3522 * M_PI / 180.0, -74.0060 * M_PI / 180.0};
    
    const int num_pairs = 3;
    double results[num_pairs];
    double dummy_result = 0.0;
    
    int count = 3333334; // Total iterations divided by 3 to maintain similar work
    while (count--) {
        ex0_vectorized(lats1, lats2, lons1, lons2, results, num_pairs);
        // Use only first result to match original output
        dummy_result = results[0];
    }
    
    printf("%.13e\n", dummy_result);
    return 0;
}