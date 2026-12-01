#include <math.h>
#include <stdio.h>

#define M_PI 3.14159265358979323846

// Vectorized version computing multiple great circle bearings simultaneously
void ex0_vectorized(const double* lat1_arr, const double* lat2_arr, 
                   const double* lon1_arr, const double* lon2_arr,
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
    // Process arrays of coordinates in batch for better cache utilization
    const int BATCH_SIZE = 1000;
    double lat1_arr[BATCH_SIZE], lat2_arr[BATCH_SIZE], 
           lon1_arr[BATCH_SIZE], lon2_arr[BATCH_SIZE];
    double results[BATCH_SIZE];
    
    // Initialize with NYC-LA coordinates but allow for multiple variations
    double base_lat1 = 40.7128 * M_PI / 180.0;
    double base_lon1 = -74.0060 * M_PI / 180.0;
    double base_lat2 = 34.0522 * M_PI / 180.0;
    double base_lon2 = -118.2437 * M_PI / 180.0;
    
    // Fill arrays with slight variations around the original coordinates
    for (int i = 0; i < BATCH_SIZE; i++) {
        lat1_arr[i] = base_lat1 + (i * 0.0001);
        lat2_arr[i] = base_lat2 + (i * 0.0001); 
        lon1_arr[i] = base_lon1 + (i * 0.0001);
        lon2_arr[i] = base_lon2 + (i * 0.0001);
    }
    
    double result = 0.0;
    int iterations = 10000; // Reduced outer loop since we process batches
    
    while (iterations--) {
        ex0_vectorized(lat1_arr, lat2_arr, lon1_arr, lon2_arr, results, BATCH_SIZE);
        // Use the first result to maintain same output behavior
        result = results[0];
    }
    
    printf("%.13e\n", result);
    return 0;
}