#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replace complex impedance calculation with phasor-based analytic solution using precomputed phase and magnitude.
// Instead of computing real/imag parts and converting via atan/sqrt, use direct analytic expression for AC steady-state response.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const long double pi = 3.141592653589793238462643383279502884L;
    long double omega = 2.0L * pi * (long double)frequency;
    long double XL = omega * (long double)inductance;
    long double magnitude_ratio = (long double)maxVoltage / sqrtl((long double)(resistance * resistance) + XL * XL);
    long double phase_shift = -atanl(XL / (long double)resistance);  // Negative because inductor current lags
    long double angular_freq_ld = omega;

    // Compute result using high-precision trigonometric evaluation
    return (double)(magnitude_ratio * cosl(angular_freq_ld * (long double)t + phase_shift));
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