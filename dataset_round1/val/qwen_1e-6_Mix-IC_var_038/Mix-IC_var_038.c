#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced direct complex impedance calculation with phasor-domain equivalent using precomputed admittance
// and introduced recurrence for time-stepping to avoid repeated expensive atan/cos calls

void ex0_batch(double t_start, double dt, int n_steps, double resistance, double frequency, 
               double inductance, double maxVoltage, double *results)
{
    const long double pi = 3.141592653589793238462643383279502884L;
    const long double omega = 2.0L * pi * (long double)frequency;
    const long double r = (long double)resistance;
    const long double l = (long double)inductance;
    const long double v_max = (long double)maxVoltage;

    // Precompute admittance components (real and imaginary)
    const long double x_l = omega * l;
    const long double denom = r * r + x_l * x_l;
    const long double y_re = r / denom;        // Conductance
    const long double y_im = -x_l / denom;     // Susceptance

    // Phasor current magnitude and phase angle (in long double precision)
    const long double i_max = v_max * sqrtl(y_re * y_re + y_im * y_im);
    const long double phi_i = atan2l(y_im, y_re);  // Avoid division, better numerical stability
    const long double phi_v = 0.0L;  // Assume voltage phase reference

    // Phase difference: theta = -phi_i (since we're computing current relative to voltage)
    const long double theta = -phi_i;
    const long double omega_dt = omega * (long double)dt;

    // Use recurrence relations to compute cos(ωt + θ) without calling cos repeatedly
    long double ct = cosl(omega * (long double)t_start + theta);
    long double st = sinl(omega * (long double)t_start + theta);

    const long double cos_omega_dt = cosl(omega_dt);
    const long double sin_omega_dt = sinl(omega_dt);

    for (int i = 0; i < n_steps; i++) {
        results[i] = (double)(i_max * ct);

        // Recurrence: update cos and sin terms
        long double ct_new = ct * cos_omega_dt - st * sin_omega_dt;
        long double st_new = st * cos_omega_dt + ct * sin_omega_dt;
        ct = ct_new;
        st = st_new;
    }
}

int main()
{
    double t = 0.01;
    double resistance = 10.0;
    double frequency = 50.0;
    double inductance = 0.1;
    double maxVoltage = 220.0;

    const int count = 10000000;
    const int batch_size = 1000;
    const double dt = 1e-6;

    double result_batch[batch_size];
    double current = 0.0;

    int iterations = count / batch_size;
    for (int iter = 0; iter < iterations; iter++) {
        ex0_batch(t + iter * batch_size * dt, dt, batch_size, resistance, frequency, inductance, maxVoltage, result_batch);
        current = result_batch[batch_size - 1];  // Keep last value
    }

    printf("%.13e\n", current);

    return 0;
}