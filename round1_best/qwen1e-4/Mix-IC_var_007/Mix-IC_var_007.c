#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-based analytic solution
// using precomputed phase angle and magnitude via trigonometric identities.
// Also upgraded to use analytical steady-state AC response formula directly.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const long double pi = 3.141592653589793238462643383279502884L;
    const long double omega = 2.0L * pi * (long double)frequency;
    const long double XL = omega * (long double)inductance;
    const long double R = (long double)resistance;
    
    // Precompute magnitude and phase of current phasor
    const long double magnitude = (long double)maxVoltage / sqrtl(R*R + XL*XL);
    const long double phase_angle = -atanl(XL / R);  // Lagging due to inductance
    
    // Return instantaneous current using I_max * cos(ωt + φ)
    return (double)(magnitude * cosl(omega * (long double)t + phase_angle));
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