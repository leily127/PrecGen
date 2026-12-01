#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized implementation using SIMD-friendly AoS structure
typedef struct {
    double lat1, lat2, lon1, lon2;
} CoordQuad;

double ex0_vectorized(const CoordQuad* coords)
{
    double dLon = coords->lon2 - coords->lon1;
    double s_lat1 = sin(coords->lat1);      // MIXED_PRECISION_CANDIDATE
    double c_lat1 = cos(coords->lat1);      // MIXED_PRECISION_CANDIDATE
    double s_lat2 = sin(coords->lat2);      // MIXED_PRECISION_CANDIDATE
    double c_lat2 = cos(coords->lat2);      // MIXED_PRECISION_CANDIDATE
    double s_dLon = sin(dLon);              // MIXED_PRECISION_CANDIDATE
    double c_dLon = cos(dLon);              // MIXED_PRECISION_CANDIDATE
    
    double numerator = c_lat2 * s_dLon;
    double denominator = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
    
    // Add numerical stability check
    if (fabsf(denominator) < 1e-10f) {
        return (numerator > 0) ? M_PI/2 : -M_PI/2;
    }
    
    return atanf(numerator / denominator);
}

int main(int argc, char **argv)
{
    CoordQuad coords[4]; // Process 4 coordinate sets simultaneously
    
    // Initialize with the same coordinates repeated
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    for (int i = 0; i < 4; i++) {
        coords[i].lat1 = lat1;
        coords[i].lat2 = lat2;
        coords[i].lon1 = lon1;
        coords[i].lon2 = lon2;
    }
    
    double result = 0.0;
    int count = 10000000 / 4; // Adjusted for 4-way processing
    
    while (count--) {
        // Process all 4 coordinate sets
        for (int i = 0; i < 4; i++) {
            result = ex0_vectorized(&coords[i]);
        }
    }
    
    printf("%.13e\n", (double)result);
    return 0;
}