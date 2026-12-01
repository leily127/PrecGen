#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized version computing multiple bearing calculations simultaneously
void ex0_vectorized(float* lat1_arr, float* lat2_arr, float* lon1_arr, float* lon2_arr, 
                    float* results, int n)
{
    for (int i = 0; i < n; i++) {
        double dLon = lon2_arr[i] - lon1_arr[i];
        double s_lat1 = sin(lat1_arr[i]);
        double c_lat1 = cos(lat1_arr[i]);
        double s_lat2 = sin(lat2_arr[i]);
        double c_lat2 = cos(lat2_arr[i]);
        double s_dLon = sin(dLon);
        double c_dLon = cos(dLon);
        // MIXED_PRECISION_CANDIDATE: Trigonometric operations could use single precision
        double numerator = c_lat2 * s_dLon;
        double denominator = (c_lat1 * s_lat2) - (s_lat1 * c_lat2 * c_dLon);
        results[i] = atanf(numerator / denominator);
    }
}

int main(int argc, char **argv)
{
    const int BATCH_SIZE = 1000;  // Process 1000 calculations at once
    double lat1_arr[BATCH_SIZE], lat2_arr[BATCH_SIZE], 
          lon1_arr[BATCH_SIZE], lon2_arr[BATCH_SIZE], 
          results[BATCH_SIZE];
    
    // Initialize all arrays with the same values for consistency check
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    for (int i = 0; i < BATCH_SIZE; i++) {
        lat1_arr[i] = lat1;
        lat2_arr[i] = lat2;
        lon1_arr[i] = lon1;
        lon2_arr[i] = lon2;
    }
    
    double result = 0.0;
    int total_count = 10000000;
    int iterations = total_count / BATCH_SIZE;
    
    for (int iter = 0; iter < iterations; iter++) {
        ex0_vectorized(lat1_arr, lat2_arr, lon1_arr, lon2_arr, results, BATCH_SIZE);
        // Take the last result to match original behavior
        result = (double)results[BATCH_SIZE - 1];
    }
    
    // Handle remaining calculations if any
    int remainder = total_count % BATCH_SIZE;
    if (remainder > 0) {
        double single_result;
        ex0_vectorized(&lat1, &lat2, &lon1, &lon2, &single_result, 1);
        result = (double)single_result;
    }
    
    printf("%.13e\n", result);
    return 0;
}