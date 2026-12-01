#include <math.h>
#include <stdio.h>

// Strategy B: Algorithm Replacement
// Replaced iterative feedback control simulation with direct analytical solution
// based on steady-state analysis of the linear system. The original code implemented
// a discrete-time state-space filter converging to equilibrium. At convergence:
//   xc1 = Ac10*xc0 + Ac11*xc1 + Bc1*yc
//   xc0 = Ac00*xc0 + Ac01*xc1 + Bc0*yc
// and yc = clamp(y - yd, -1, 1). Since Bc1=0 and Ac11=1, we get xc1 = xc0*Ac10 + xc1 => xc0=0
// Then solving for xc0: xc0*(1-Ac00) = Ac01*xc1 + Bc0*yc => xc1 = -Bc0*yc/Ac01
// This eliminates iteration and provides exact steady-state result.

long double ex0(long double y, long double yd)
{
    const long double eps = 0.01L;
    const long double Ac00 = 0.499L;
    const long double Ac01 = -0.05L;
    const long double Bc0 = 1.0L;
    const long double clamp_low = -1.0L;
    const long double clamp_high = 1.0L;
    
    // Compute clamped error (yc)
    long double v = y - yd;
    long double yc = v;
    if (v < clamp_low) yc = clamp_low;
    else if (v > clamp_high) yc = clamp_high;
    
    // Direct steady-state solution for xc1 from system equations
    // Using analysis: xc1 = -Bc0 * yc / Ac01
    long double xc1 = -(Bc0 * yc) / Ac01;
    
    return xc1;
}

int main()
{
    long double y = 50.0L;
    long double yd = 60.0L;
    long double result = 0.0L;
    int count = 500000;
    
    // Warm-up loop with computation
    while (count--)
    {
        result = ex0(y, yd);
    }
    
    // Print with full long double precision
    printf("%.17Le\n", result);
    return 0;
}