#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-domain magnitude/phase decomposition
// using trigonometric identities to avoid explicit real/imaginary components

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Compute magnitude of current using |V| / |Z|
    double inductive_reactance = omega * inductance;
    double impedance_magnitude = sqrt(resistance * resistance + inductive_reactance * inductive_reactance);
    double maxCurrent = maxVoltage / impedance_magnitude;

    // Phase angle of current: theta = -arctan(X_L / R)
    double phase_current = -atan2(inductive_reactance, resistance);

    // Total phase: omega*t + phase_current
    return maxCurrent * cos(omega * t + phase_current);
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