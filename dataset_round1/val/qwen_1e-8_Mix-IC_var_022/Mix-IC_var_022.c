#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-based analytic solution
// using precomputed phase shift and magnitude via trigonometric identities.
// The original computed current as projection of rotating phasor; now we use
// equivalent time-shifted sinusoid with analytically derived phase angle.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Instead of computing real/imag parts and converting to polar form,
    // directly compute magnitude and phase using analytical expressions:
    double magnitude = maxVoltage / sqrt(resistance * resistance + (omega * inductance) * (omega * inductance));
    
    // Phase lag is -arctan(omega*L/R), so total phase becomes: omega*t - arctan(omega*L/R)
    double phase_lag = atan2(omega * inductance, resistance);  // positive angle for lag
    double instantaneous_phase = omega * t - phase_lag;
    
    return magnitude * cos(instantaneous_phase);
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