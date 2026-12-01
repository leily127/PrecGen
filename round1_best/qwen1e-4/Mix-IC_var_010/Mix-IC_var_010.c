#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced direct complex impedance computation with phasor-based analytical solution
// using trigonometric identity to avoid explicit real/imaginary decomposition.
// The physics remains equivalent: series RL circuit under sinusoidal excitation.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    const double reactance = omega * inductance;
    const double magnitude_ratio = maxVoltage / sqrt(resistance*resistance + reactance*reactance);
    const double phase_shift = -atan2(reactance, resistance); // negative due to inductive lag
    const double angular_freq = omega;
    
    // Direct evaluation of |V|/|Z| * cos(ωt + φ), where φ includes impedance phase
    return magnitude_ratio * cos(angular_freq * t + phase_shift);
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