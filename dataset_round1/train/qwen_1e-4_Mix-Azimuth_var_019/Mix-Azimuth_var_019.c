#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

typedef struct {
    double lat1, lat2, lon1, lon2;
} LocationPair;

double ex0_batch(const LocationPair* pairs, int n)
{
    double result = 0.0;
    
    for (int i = 0; i < n; i++) {
        const LocationPair p = pairs[i];
        
        double dLon = p.lon2 - p.lon1;
        double s_lat1 = sin(p.lat1);
        double c_lat1 = cos(p.lat1);
        double s_lat2 = sin(p.lat2);
        double c_lat2 = cos(p.lat2);
        double s_dLon = sin(dLon);
        double c_dLon = cos(dLon);
        
        // MIXED_PRECISION_CANDIDATE: This calculation could use double precision
        // for better accuracy in the division operation
        double numerator = c_lat2 * s_dLon;
        double denominator = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
        double r = atanf(numerator / denominator);
        
        result += r;
    }
    
    return result / n;  // Return average bearing
}

int main(int argc, char **argv)
{
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    LocationPair batch[4];
    for (int i = 0; i < 4; i++) {
        batch[i].lat1 = lat1;
        batch[i].lat2 = lat2;
        batch[i].lon1 = lon1;
        batch[i].lon2 = lon2;
    }
    
    double result = 0.0;
    int count = 10000000 / 4;  // Adjusted for batch processing
    
    while (count--) {
        result = ex0_batch(batch, 4);
    }
    
    printf("%.13e\n", (double)result);
    return 0;
}