#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

double ex0_batch(float* lats1, float* lats2, float* lons1, float* lons2, int n)
{
    double results[8]; // SIMD-like processing of 8 points
    
    for (int i = 0; i < n; i += 8) {
        int remaining = (n - i < 8) ? n - i : 8;
        
        // Process 8 points simultaneously in a vectorized manner
        double dLon_vals[8], s_lat1_vals[8], c_lat1_vals[8];
        double s_lat2_vals[8], c_lat2_vals[8], s_dLon_vals[8], c_dLon_vals[8];
        
        for (int j = 0; j < remaining; j++) {
            int idx = i + j;
            if (idx < n) {
                dLon_vals[j] = lons2[idx] - lons1[idx];
                
                // MIXED_PRECISION_CANDIDATE: These trig operations can use double precision
                s_lat1_vals[j] = sin(lats1[idx]);
                c_lat1_vals[j] = cos(lats1[idx]);
                s_lat2_vals[j] = sin(lats2[idx]);
                c_lat2_vals[j] = cos(lats2[idx]);
                s_dLon_vals[j] = sin(dLon_vals[j]);
                c_dLon_vals[j] = cos(dLon_vals[j]);
            }
        }
        
        // Calculate the formula for all 8 points
        for (int j = 0; j < remaining; j++) {
            if (i + j < n) {
                double numerator = c_lat2_vals[j] * s_dLon_vals[j];
                double denominator = (c_lat1_vals[j] * s_lat2_vals[j]) - 
                                   (s_lat1_vals[j] * c_lat2_vals[j] * c_dLon_vals[j]);
                
                // MIXED_PRECISION_CANDIDATE: atanf is sufficient for bearing calculation
                results[j] = atanf(numerator / denominator);
            }
        }
        
        // Return the last computed result to match original behavior
        if (i + remaining == n) {
            return results[remaining - 1];
        }
    }
    
    return 0.0;
}

int main(int argc, char **argv)
{
    // Create arrays to process multiple identical points at once
    // This simulates batch/SIMD processing
    double lat1_arr[8];
    double lat2_arr[8];
    double lon1_arr[8];
    double lon2_arr[8];
    
    // Fill arrays with the same values to maintain original logic
    double lat1 = 40.7128 * M_PI / 180.0;
    double lon1 = -74.0060 * M_PI / 180.0;
    double lat2 = 34.0522 * M_PI / 180.0;
    double lon2 = -118.2437 * M_PI / 180.0;
    
    for (int i = 0; i < 8; i++) {
        lat1_arr[i] = lat1;
        lat2_arr[i] = lat2;
        lon1_arr[i] = lon1;
        lon2_arr[i] = lon2;
    }
    
    double result = 0.0;
    int count = 10000000;
    
    // Process in batches to simulate parallelism
    while (count--) {
        result = ex0_batch(lat1_arr, lat2_arr, lon1_arr, lon2_arr, 8);
    }
    
    printf("%.13e\n", (double)result);
    return 0;
}