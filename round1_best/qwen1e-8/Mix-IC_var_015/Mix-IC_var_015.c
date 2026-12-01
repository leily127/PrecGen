#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced complex impedance division with precomputed amplitude and phase using trigonometric identity.
// Instead of computing real/imaginary components and converting to polar form each time,
// we analytically derive magnitude and phase angle once and reuse them in a simplified time-domain expression.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Precompute magnitude and phase of current response symbolically
    const double reactance = omega * inductance;
    const double magnitude = maxVoltage / sqrt(resistance*resistance + reactance*reactance);
    
    // Phase lag due to inductor: theta = -arctan(omega*L / R)
    const double phase_lag = atan2(reactance, resistance);  // = arctan(X/R), positive for inductive load
    
    // Final signal: I(t) = magnitude * cos(omega*t - phase_lag)
    // Using cos(a-b) = cos(a)cos(b) + sin(a)sin(b) is possible but not beneficial here;
    // instead we directly use built-in cos with shifted argument for clarity and accuracy.
    return magnitude * cos(omega * t - phase_lag);
}

int main()
{
    double t = 0.01;
    double resistance = 10.0;
    double frequency = 50.0;
    double inductance = 0.1;
    double maxVoltage = 220.0;

    double current = 0;
    int count = 10000000;
    while (count--)
    {
        current = ex0(t, resistance, frequency, inductance, maxVoltage);
    }
    printf("%.13e\n", current);

    return 0;
}