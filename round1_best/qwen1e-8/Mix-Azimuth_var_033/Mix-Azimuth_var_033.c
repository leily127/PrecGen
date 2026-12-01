#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized version computing 4 bearings simultaneously using double for better performance
void ex0_vectorized(float* lat1_vec, float* lat2_vec, float* lon1_vec, float* lon2_vec, float* results, int n)
{
    for (int i = 0; i < n; i++) {
        double dLon = lon2_vec[i] - lon1_vec[i];
        double s_lat1 = sin(lat1_vec[i]);
        double c_lat1 = cos(lat1_vec[i]);
        double s_lat2 = sin(lat2_vec[i]);
        double c_lat2 = cos(lat2_vec[i]);
        double s_dLon = sin(dLon);
        double c_dLon = cos(dLon);
        // MIXED_PRECISION_CANDIDATE: Using double for trigonometric calculations
        results[i] = atanf((c_lat2 * s_dLon) / ((c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon)));
    }
}

int main(int argc, char **argv)
{
    // Set up 4 different city pairs to process simultaneously
    double lat1_vec[4] = {40.7128 * M_PI / 180.0, 51.5074 * M_PI / 180.0, 35.6762 * M_PI / 180.0, 55.7558 * M_PI / 180.0f};
    double lon1_vec[4] = {-74.0060 * M_PI / 180.0, -0.1278 * M_PI / 180.0, 139.6503 * M_PI / 180.0, 37.6173 * M_PI / 180.0f};
    double lat2_vec[4] = {34.0522 * M_PI / 180.0, 48.8566 * M_PI / 180.0, 34.0479 * M_PI / 180.0, 40.4000 * M_PI / 180.0f};
    double lon2_vec[4] = {-118.2437 * M_PI / 180.0, 2.3522 * M_PI / 180.0, -118.2437 * M_PI / 180.0, -3.7000 * M_PI / 180.0f};
    
    double results[4];
    int count = 2500000; // Total iterations divided by 4
    
    while (count--) {
        ex0_vectorized(lat1_vec, lat2_vec, lon1_vec, lon2_vec, results, 4);
    }
    
    // Print the result for the first pair (original calculation)
    printf("%.13e\n", (double)results[0]);
    return 0;
}