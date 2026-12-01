#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Mixed-precision implementation of bearing calculation with error handling
double ex0_mixed_precision(double lat1, double lat2, double lon1, double lon2)
{
    // MIXED_PRECISION_CANDIDATE: Use double for trigonometric computations where precision loss is acceptable
    double dLon = lon2 - lon1;
    double s_lat1 = sin(lat1);
    double c_lat1 = cos(lat1);
    double s_lat2 = sin(lat2);
    double c_lat2 = cos(lat2);
    double s_dLon = sin(dLon);
    double c_dLon = cos(dLon);
    
    // Compute denominator carefully to avoid division by near-zero values
    double denom = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
    
    // Error handling for near-antipodal points
    if (fabsf(denom) < 1e-8f) {
        // Return a meaningful default when calculation becomes unstable
        return 0.0;
    }
    
    double r = atanf((c_lat2 * s_dLon) / denom);
    return r;
}

int main(int argc, char **argv)
{
    // MIXED_PRECISION_CANDIDATE: Input coordinates stored as floats for consistency
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    double result = 0.0;
    int count = 10000000;
    
    while (count--)
    {
        result = ex0_mixed_precision(lat1, lat2, lon1, lon2);
    }
    
    // Cast to double for consistent printing
    printf("%.13e\n", (double)result);
    return 0;
}