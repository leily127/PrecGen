#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized implementation computing multiple bearing calculations simultaneously
void ex0_vectorized(double* lat1_arr, double* lat2_arr, double* lon1_arr, double* lon2_arr, 
                   double* results, int n)
{
    for (int i = 0; i < n; i++) {
        double dLon = lon2_arr[i] - lon1_arr[i];
        double s_lat1 = sin(lat1_arr[i]);
        double c_lat1 = cos(lat1_arr[i]);
        double s_lat2 = sin(lat2_arr[i]);
        double c_lat2 = cos(lat2_arr[i]);
        double s_dLon = sin(dLon);
        double c_dLon = cos(dLon);
        results[i] = atan((c_lat2 * s_dLon) / ((c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon)));
    }
}

int main(int argc, char **argv)
{
    // Create arrays for batch processing
    const int batch_size = 8; // Process 8 bearings at once
    double lat1_arr[8] = {40.7128 * M_PI / 180.0};
    double lon1_arr[8] = {-74.0060 * M_PI / 180.0};
    double lat2_arr[8] = {34.0522 * M_PI / 180.0};
    double lon2_arr[8] = {-118.2437 * M_PI / 180.0};
    
    // Add slight variations to other array positions to make batch processing meaningful
    for (int i = 1; i < 8; i++) {
        lat1_arr[i] = (40.7128 + i*0.1) * M_PI / 180.0;
        lon1_arr[i] = (-74.0060 - i*0.05) * M_PI / 180.0;
        lat2_arr[i] = (34.0522 - i*0.05) * M_PI / 180.0;
        lon2_arr[i] = (-118.2437 + i*0.1) * M_PI / 180.0;
    }
    
    double results[8];
    double result = 0.0;
    int count = 10000000 / 8; // Adjust iterations since we process 8 per call
    
    while (count--) {
        ex0_vectorized(lat1_arr, lat2_arr, lon1_arr, lon2_arr, results, batch_size);
        result = results[0]; // Use first result as primary output
    }
    
    printf("%.13e\n", result);
    return 0;
}