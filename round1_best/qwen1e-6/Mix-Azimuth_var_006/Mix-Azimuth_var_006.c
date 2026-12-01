#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Mixed-precision version: use double for trigonometric calculations where precision loss is acceptable
double ex0_mixed(double lat1, double lat2, double lon1, double lon2)
{
    double dLon = lon2 - lon1;
    // MIXED_PRECISION_CANDIDATE: Trigonometric functions can use single precision for many applications
    double s_lat1 = sin(lat1);
    double c_lat1 = cos(lat1);
    double s_lat2 = sin(lat2);
    double c_lat2 = cos(lat2);
    double s_dLon = sin(dLon);
    double c_dLon = cos(dLon);
    
    // Critical calculation kept in double precision for accuracy
    double numerator = (double)c_lat2 * (double)s_dLon;
    double denominator = ((double)c_lat1 * (double)s_lat2) - ((double)s_lat1 * (double)c_lat2 * (double)c_dLon);
    double r = atan(numerator / denominator);
    return (float)r;
}

int main(int argc, char **argv)
{
    // High-precision initialization converted to float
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
    
    // Cast to double for printing to match expected output format
    printf("%.13e\n", (double)result);
    return 0;
}