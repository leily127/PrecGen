#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance computation with phasor-based analytical solution
// using precomputed phase shift and magnitude via trigonometric identities.
// This avoids repeated atan/cos computations by solving the steady-state RLC response
// using a single cos + sin formulation derived from phasor algebra.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    
    // Instead of computing current_re and current_im separately and using atan,
    // we derive the total phase offset analytically: theta = -atan(omega*L/R)
    // Then use identity: cos(a + theta) = cos(a)cos(theta) - sin(a)sin(theta)
    // where cos(theta) = R / |Z|, sin(theta) = (omega*L) / |Z|
    
    double reactance = omega * inductance;
    double impedance_mag = sqrt(resistance*resistance + reactance*reactance);
    
    // Precompute phase components: cos(theta) and sin(theta) where theta = -atan(X/R)
    // Since theta is negative, sin term will contribute positively in expansion
    double cos_theta = resistance / impedance_mag;
    double sin_theta = reactance / impedance_mag;
    
    double angle = omega * t;
    double ca = cos(angle);
    double sa = sin(angle);
    
    // Apply trig identity: cos(omega*t + theta) = cos(omega*t)cos(theta) - sin(omega*t)sin(theta)
    double phase_factor = ca * cos_theta - sa * sin_theta;
    
    // Max current is V0 / |Z|, so final result is (V0 / |Z|) * phase_factor
    return (maxVoltage / impedance_mag) * phase_factor;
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