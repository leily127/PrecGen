#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced complex impedance division with precomputed amplitude and phase lookup
// using trigonometric identities to avoid repeated atan/cos computations.
// Instead of computing phase angle and applying cosine, we use direct real/imaginary
// decomposition with sin/cos of the time-dependent term.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const double pi = 3.14159265359;
    const double omega = 2.0 * pi * frequency;
    const double XL = omega * inductance;
    const double Z_sq = resistance * resistance + XL * XL;

    // Precompute magnitude factor and phase components
    const double inv_Z = 1.0 / sqrt(Z_sq);           // |I| / V
    const double cos_phi = resistance * inv_Z;       // cos(φ) = R / |Z|
    const double sin_phi = -XL * inv_Z;              // sin(φ) = -X_L / |Z|

    const double vt = omega * t;
    const double cos_vt = cos(vt);
    const double sin_vt = sin(vt);

    // Use cos(a + b) = cos(a)cos(b) - sin(a)sin(b)
    // But since we have cos_phi = cos(φ), sin_phi = sin(φ),
    // then: cos(ωt + φ) = cos(ωt)cos(φ) - sin(ωt)sin(φ)
    const double phase_factor = cos_vt * cos_phi - sin_vt * sin_phi;

    return (maxVoltage * inv_Z) * phase_factor;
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