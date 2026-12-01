#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-based analytic solution
// using trigonometric identity to avoid explicit real/imaginary decomposition.
// The new method computes the same steady-state AC current response but through
// a simplified magnitude and phase shift formula derived from circuit theory.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Compute magnitude of current using |I| = |V| / |Z|
    double impedanceMagnitude = sqrt(resistance * resistance + (omega * inductance) * (omega * inductance));
    double maxCurrent = maxVoltage / impedanceMagnitude;
    
    // Phase angle of impedance: phi = arctan(omega*L / R)
    // Current lags voltage by this phase angle
    double phaseLag = atan(omega * inductance / resistance);
    
    // Total phase at time t: omega*t - phaseLag
    // Using cos(a-b) = cos(a)cos(b) + sin(a)sin(b) for numerical stability near peaks
    double wt = omega * t;
    return maxCurrent * (cos(wt) * cos(phaseLag) + sin(wt) * sin(phaseLag));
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