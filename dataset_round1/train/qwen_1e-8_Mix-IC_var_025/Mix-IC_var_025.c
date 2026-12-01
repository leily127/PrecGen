#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replace direct complex impedance computation with phasor-based analytic solution
// using precomputed phase shift and magnitude via trigonometric identities.
// Original used runtime arctangent and square roots; this variant replaces
// the core algorithm with a mathematically equivalent but more stable
// formulation using known identity: Re{ V e^{iωt} / Z } = |V/Z| cos(ωt + arg(Z))

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    const double reactance = omega * inductance;

    // Precompute magnitude and phase of impedance
    // |Z| = sqrt(R² + X_L²), phase φ = atan2(X_L, R)
    // Then I_max = V_max / |Z|, and current = I_max * cos(ωt - φ) for inductive load
    const double impedance_mag = sqrt(resistance * resistance + reactance * reactance);
    const double maxCurrent = maxVoltage / impedance_mag;
    const double phase_shift = atan2(reactance, resistance); // positive for inductor

    // Use cosine addition rule: cos(a - b) = cos(a)cos(b) + sin(a)sin(b)
    const double angle = omega * t;
    const double cos_omega_t = cos(angle);
    const double sin_omega_t = sin(angle);
    const double cos_phi = resistance / impedance_mag;   // cos(φ) = R / |Z|
    const double sin_phi = reactance / impedance_mag;   // sin(φ) = X_L / |Z|

    // Now: cos(ωt - φ) = cos(ωt)cos(φ) + sin(ωt)sin(φ)
    return maxCurrent * (cos_omega_t * cos_phi + sin_omega_t * sin_phi);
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