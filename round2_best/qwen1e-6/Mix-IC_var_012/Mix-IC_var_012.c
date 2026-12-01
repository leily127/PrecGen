#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-domain magnitude and phase decomposition
// using trigonometric identities to avoid explicit real/imaginary components.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Compute magnitude of current directly from |V| / |Z|
    double magnitude_Z = sqrt(resistance * resistance + (omega * inductance) * (omega * inductance));
    double maxCurrent = maxVoltage / magnitude_Z;
    
    // Phase angle of impedance: phi_Z = arctan(omega*L/R)
    // Current lags voltage by this angle: theta = -phi_Z
    double theta = -atan2(omega * inductance, resistance);
    
    // Return instantaneous current: i(t) = I_max * cos(omega*t + theta)
    return maxCurrent * cos(omega * t + theta);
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