#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Mixed-precision implementation: use double for intermediate calculations
// where precision loss is acceptable, keep key results in double
double ex0_float(double lat1, double lat2, double lon1, double lon2)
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
    double r = atanf(numerator / denominator);  // MIXED_PRECISION_CANDIDATE
    return r;
}

int main(int argc, char **argv)
{
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    double result = 0.0;
    int count = 10000000;
    
    // Convert to double for mixed-precision calculation
    double f_lat1 = (float)lat1;     // MIXED_PRECISION_CANDIDATE
    double f_lon1 = (float)lon1;     // MIXED_PRECISION_CANDIDATE
    double f_lat2 = (float)lat2;     // MIXED_PRECISION_CANDIDATE
    double f_lon2 = (float)lon2;     // MIXED_PRECISION_CANDIDATE
    
    while (count--)
    {
        double temp_result = ex0_float(f_lat1, f_lat2, f_lon1, f_lon2);
        result = (double)temp_result;  // Convert back to double for output consistency
    }
    
    printf("%.13e\n", result);
    return 0;
}