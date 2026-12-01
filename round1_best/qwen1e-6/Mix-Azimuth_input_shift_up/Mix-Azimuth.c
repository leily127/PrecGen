#include <math.h>
#include <stdio.h>
/* Auto-generated variant from Mix-Azimuth: input_shift_up */

#define M_PI 3.14159265358979323846

double ex0(double lat1, double lat2, double lon1, double lon2)
{
    double dLon = lon2 - lon1;
    double s_lat1 = sin(lat1);
    double c_lat1 = cos(lat1);
    double s_lat2 = sin(lat2);
    double c_lat2 = cos(lat2);
    double s_dLon = sin(dLon);
    double c_dLon = cos(dLon);
    double r = atan((c_lat2 * s_dLon) / ((c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon)));
    return r;
}

int main(int argc, char **argv)
{
    double lat1 = 44.78408 * M_PI / 180.0;
    double lon1 = -81.40660000000001 * M_PI / 180.0;
    double lat2 = 37.45742 * M_PI / 180.0;
    double lon2 = -130.06807 * M_PI / 180.0;
    double result = 0.0;
    int count = 10000000;
    while (count--)
    {
        result = ex0(lat1, lat2, lon1, lon2);
    }
    printf("%.13e\n", result);
    return 0;
}