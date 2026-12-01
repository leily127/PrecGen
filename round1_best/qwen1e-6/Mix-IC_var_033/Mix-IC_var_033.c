#include <math.h>
#include <stdio.h>

// Strategy: C. Data Layout / Parallelism
// Restructured to compute multiple time points simultaneously using array-of-structs layout
// Enables potential vectorization and batch processing while preserving per-sample accuracy

typedef struct {
    double t;
    double current;
} TimeCurrentPair;

void ex0_batch(TimeCurrentPair* samples, int n_samples, double resistance, double frequency, double inductance, double maxVoltage)
{
    double pi = 3.14159265359;
    double angular_freq = 2.0 * pi * frequency;
    double impedance_re = resistance;
    double impedance_im = angular_freq * inductance;
    double denom = (impedance_re * impedance_re) + (impedance_im * impedance_im);
    
    double maxCurrent = maxVoltage / sqrt(denom); // |V| / |Z|
    double theta = -atan2(impedance_im, impedance_re); // phase angle of current relative to voltage
    
    for (int i = 0; i < n_samples; i++) {
        double phase = angular_freq * samples[i].t + theta;
        samples[i].current = maxCurrent * cos(phase);
    }
}

int main()
{
    const int n_samples = 10;
    TimeCurrentPair samples[n_samples];
    
    // Initialize time points evenly spaced
    for (int i = 0; i < n_samples; i++) {
        samples[i].t = 0.01 + i * 0.001;
        samples[i].current = 0.0;
    }

    double resistance = 10.0;
    double frequency = 50.0;
    double inductance = 0.1;
    double maxVoltage = 220.0;

    // Run many iterations for benchmarking/stability
    int count = 1000000;
    while (count--) {
        ex0_batch(samples, n_samples, resistance, frequency, inductance, maxVoltage);
    }

    // Output the first result to match original program's behavior
    printf("%.13e\n", samples[0].current);

    return 0;
}