#include <math.h>
#include <stdio.h>

// Strategy: C. Data Layout / Parallelism
// Restructured to compute multiple time points at once using array-of-structs layout
// Enables potential vectorization and batch processing

typedef struct {
    double t;
    double current;
} TimeCurrentPair;

void ex0_batch(TimeCurrentPair *pairs, int n, 
               double resistance, double frequency, double inductance, double maxVoltage)
{
    double pi = 3.14159265359;
    double impedance_re = resistance;
    double impedance_im = (2.0 * pi) * frequency * inductance;
    double denom = (impedance_re * impedance_re) + (impedance_im * impedance_im);
    double mag_factor = maxVoltage / denom;
    double phase_offset = atan(-impedance_im / impedance_re);
    double angular_freq = 2.0 * pi * frequency;

    // Process all time points in batch
    for (int i = 0; i < n; i++) {
        double t = pairs[i].t;
        double phase = angular_freq * t + phase_offset;
        pairs[i].current = sqrt(impedance_re*impedance_re + impedance_im*impedance_im) * mag_factor * cos(phase);
    }
}

int main()
{
    const int num_points = 7;
    TimeCurrentPair pairs[num_points];
    
    // Initialize multiple time points
    for (int i = 0; i < num_points; i++) {
        pairs[i].t = 0.01 + i * 0.001;
    }

    double resistance = 10.0;
    double frequency = 50.0;
    double inductance = 0.1;
    double maxVoltage = 220.0;

    // Repeat batch computation for performance measurement
    int count = 1428571; // ~10M total calls (1428571 * 7 ≈ 10M)
    while (count--) {
        ex0_batch(pairs, num_points, resistance, frequency, inductance, maxVoltage);
    }

    // Output final value of first time point to match original behavior
    printf("%.13e\n", pairs[0].current);

    return 0;
}