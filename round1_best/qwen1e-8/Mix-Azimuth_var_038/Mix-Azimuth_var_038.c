#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Mixed-precision implementation of bearing calculation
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
    
    // Critical calculation kept in higher precision
    double numerator = c_lat2 * s_dLon;
    double denominator = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
    
    return atanf(numerator / denominator);  // MIXED_PRECISION_CANDIDATE
}

int main(int argc, char **argv)
{
    // Input coordinates in radians (converted from degrees)
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    double result = 0.0;
    int count = 10000000;
    
    while (count--)
    {
        result = ex0_mixed(lat1, lat2, lon1, lon2);
    }
    
    // Cast to double for printing to match original precision
    printf("%.13e\n", (double)result);
    return 0;
}