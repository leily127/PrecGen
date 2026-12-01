#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replace direct impedance computation with phasor-based analytic solution using complex exponential
// Original used explicit real/imaginary decomposition; we use Euler's formula and simplify algebraically

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Instead of computing current via complex division, derive closed-form magnitude and phase
    // |I| = V / |Z| = V / sqrt(R^2 + (omega*L)^2)
    // phi_I = -atan(omega*L / R)
    // Then: i(t) = |I| * cos(omega*t + phi_I)
    
    double reactance = omega * inductance;
    double magnitude_Z = sqrt(resistance * resistance + reactance * reactance);
    double maxCurrent = maxVoltage / magnitude_Z;
    
    // Phase angle of current lags: theta = -arctan(X/R)
    double theta = -atan2(reactance, resistance);
    
    // Use fused multiply-add for time-frequency product
    double phase = omega * t + theta;
    return maxCurrent * cos(phase);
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