#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced complex impedance calculation with phasor-based analytic solution using direct magnitude and phase
// Instead of computing real and imaginary components separately, we compute the magnitude and phase angle directly
// using the known formula for RL circuit current amplitude and phase lag.

double ex0(double t, double resistance, double frequency, double inductance, double maxVoltage)
{
    const long double pi = 3.141592653589793238462643383279502884L;
    long double omega = 2.0L * pi * (long double)frequency;
    long double inductive_reactance = omega * (long double)inductance;
    long double magnitude_Z = sqrtl((long double)(resistance * resistance) + inductive_reactance * inductive_reactance);
    
    // Direct computation of current amplitude
    long double maxCurrent = (long double)maxVoltage / magnitude_Z;
    
    // Phase angle of current (lagging)
    long double theta = -atanl(inductive_reactance / (long double)resistance);
    
    // Angular argument
    long double phase = omega * (long double)t + theta;
    
    return (double)(maxCurrent * cosl(phase));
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