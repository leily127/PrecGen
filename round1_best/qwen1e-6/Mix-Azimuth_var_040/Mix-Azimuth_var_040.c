#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Mixed-precision implementation for Haversine-based bearing calculation
// Using double for intermediate calculations where precision loss is acceptable
double ex0_mixed(double lat1, double lat2, double lon1, double lon2)
{
    double dLon = lon2 - lon1;
    double s_lat1 = sin(lat1);      // MIXED_PRECISION_CANDIDATE
    double c_lat1 = cos(lat1);      // MIXED_PRECISION_CANDIDATE
    double s_lat2 = sin(lat2);      // MIXED_PRECISION_CANDIDATE
    double c_lat2 = cos(lat2);      // MIXED_PRECISION_CANDIDATE
    double s_dLon = sin(dLon);      // MIXED_PRECISION_CANDIDATE
    double c_dLon = cos(dLon);      // MIXED_PRECISION_CANDIDATE
    
    double numerator = c_lat2 * s_dLon;
    double denominator = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
    
    // Check for potential division by zero or numerical instability
    if (fabsf(denominator) < 1e-10f) {
        // Fallback for near-antipodal points or identical coordinates
        return 0.0;
    }
    
    double r = atanf(numerator / denominator);
    return r;
}

int main(int argc, char **argv)
{
    // Convert to double for mixed precision
    double lat1 = (float)(40.7128 * M_PI / 180.0);
    double lon1 = (float)(-74.0060 * M_PI / 180.0);
    double lat2 = (float)(34.0522 * M_PI / 180.0);
    double lon2 = (float)(-118.2437 * M_PI / 180.0);
    
    double result = 0.0;
    int count = 10000000;
    
    while (count--)
    {
        result = ex0_mixed(lat1, lat2, lon1, lon2);
    }
    
    // Cast to double for consistent printing
    printf("%.13e\n", (double)result);
    return 0;
}