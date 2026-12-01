#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-based analytical solution
// using precomputed phase and magnitude via trigonometric identities to avoid atan/sqrt

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Compute inductive reactance and magnitude of impedance
    double XL = omega * inductance;
    double Z_mag_sq = resistance * resistance + XL * XL;
    
    // Instead of computing current_re/current_im and using atan(sqrt(...)),
    // use identity: cos(phi) = R/|Z|, sin(phi) = -XL/|Z| => phase shift phi = atan(-XL/R)
    // Then: cos(wt + phi) = cos(wt)cos(phi) - sin(wt)sin(phi)
    double inv_Z_mag = 1.0 / sqrt(Z_mag_sq);
    double cos_phi = resistance * inv_Z_mag;
    double sin_phi = -XL * inv_Z_mag;
    
    double wt = omega * t;
    double cos_wt = cos(wt);
    double sin_wt = sin(wt);
    
    double maxCurrent = maxVoltage * inv_Z_mag;
    double phase_corrected_cos = cos_wt * cos_phi - sin_wt * sin_phi;
    
    return maxCurrent * phase_corrected_cos;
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