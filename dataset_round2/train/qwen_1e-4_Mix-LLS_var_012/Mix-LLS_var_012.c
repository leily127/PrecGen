#include <math.h>
#include <stdio.h>

// Strategy: B. Algorithm Replacement
// Replaced iterative state-space integration with a direct analytical solution
// based on steady-state analysis of the 2x2 system matrix.
// The original code computes the fixed point of a linear dynamical system:
// x_{n+1} = A*x_n + B*y_c, where y_c = clip(y - yd, -1, 1)
// At convergence: x* = (I - A)^{-1} * B * y_c

long double ex0(long double y, long double yd)
{
    const long double eps = 0.01L;
    const long double Ac00 = 0.499L;
    const long double Ac01 = -0.05L;
    const long double Ac10 = 0.01L;
    const long double Ac11 = 1.0L;
    const long double Bc0 = 1.0L;
    const long double Bc1 = 0.0L;
    const long double Cc0 = 564.48L;

    // Compute clipped input once
    long double v = y - yd;
    long double yc;
    if (v < -1.0L) {
        yc = -1.0L;
    } else if (v > 1.0L) {
        yc = 1.0L;
    } else {
        yc = v;
    }

    // Analytical steady-state solution: x* = inv(I - A) * B * yc
    // [xc0]   [1-Ac00   -Ac01]^-1 [Bc0]
    // [xc1] = [-Ac10   1-Ac11]    [Bc1] * yc
    long double det = (1.L - Ac00) * (1.L - Ac11) - Ac01 * Ac10;
    
    // Since Ac11 == 1.0, (1-Ac11)==0 -> determinant simplifies to -Ac01*Ac10
    // But in this case det = (1-0.499)*(0) - (-0.05)*(0.01) = 0.0005
    det = -Ac01 * Ac10;  // because (1-Ac11) == 0
    
    long double inv_I_minus_A_00 = (1.L - Ac11) / det;  // 0/det = 0
    long double inv_I_minus_A_01 = Ac01 / det;
    long double inv_I_minus_A_10 = Ac10 / det;
    long double inv_I_minus_A_11 = (1.L - Ac00) / det;

    // Only xc1 is returned; xc1* = (inv_I_minus_A_10 * Bc0 + inv_I_minus_A_11 * Bc1) * yc
    long double xc1 = inv_I_minus_A_10 * Bc0 * yc; // since Bc1 == 0

    return xc1;
}

int main()
{
    long double y = 50.0L;
    long double yd = 60.0L;
    long double result = 0.0L;
    int count = 500000;
    while (count--) {
        result = ex0(y, yd);
    }
    printf("%.17Le\n", result);
    return 0;
}