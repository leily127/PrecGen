#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-domain analytic solution
// using trigonometric identity to avoid atan/sqrt instability and improve accuracy

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Instead of computing phase angle via atan(im/re), use identity:
    // cos(phi) = R / |Z|, sin(phi) = -X_L / |Z|
    // Then: cos(omega*t + phi) = cos(omega*t)cos(phi) - sin(omega*t)sin(phi)
    const double reactance = omega * inductance;
    const double impedance_mag_sq = resistance*resistance + reactance*reactance;
    const double impedance_mag = sqrt(impedance_mag_sq);
    
    // Normalize phasor components directly
    const double cos_phi = resistance   / impedance_mag;
    const double sin_phi = reactance    / impedance_mag;  // positive for inductor
    
    const double wt = omega * t;
    const double cos_wt = cos(wt);
    const double sin_wt = sin(wt);
    
    // Use identity: cos(wt + phi) = cos(wt)cos(phi) - sin(wt)sin(phi)
    // But note: current lags voltage in inductor -> phase is negative
    // So effectively: cos(wt + phi) = cos(wt)cos(|phi|) + sin(wt)sin(|phi|)
    const double phase_correction = cos_wt * cos_phi + sin_wt * sin_phi;
    
    return (maxVoltage / impedance_mag) * phase_correction;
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