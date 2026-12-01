#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replace direct complex division with polar form computation to avoid potential numerical issues
// and restructure using magnitude/phase directly instead of rectangular components

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Compute inductive reactance and impedance magnitude
    double reactance = omega * inductance;
    double impedance_mag = sqrt(resistance * resistance + reactance * reactance);
    
    // Instead of computing real/imaginary parts and converting back,
    // work directly in polar form:
    // |I| = |V| / |Z|, and phase angle phi = -atan(reactance/resistance)
    double maxCurrent = maxVoltage / impedance_mag;
    double phi_z = atan2(reactance, resistance);  // phase of impedance
    double current_phase = -phi_z;                // current lags by impedance phase
    
    // Total phase in cosine: omega*t + current_phase
    return maxCurrent * cos(omega * t + current_phase);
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