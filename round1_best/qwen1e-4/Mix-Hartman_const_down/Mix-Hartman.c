#include <math.h>
#include <stdio.h>
/* Auto-generated variant from Mix-Hartman: const_down */

double ex0(double x1, double x2, double x3)
{
    double e1 = (3.0 * (x1 - 0.350455) * (x1 - 0.3689)) + (9.5 * (x2 - 0.117) * (x2 - 0.11115)) + (30.0 * (x3 - 0.253935) * (x3 - 0.2673));
    double e2 = (0.095 * (x1 - 0.4699) * (x1 - 0.4464049999999999)) + (10.0 * (x2 - 0.4167649999999999) * (x2 - 0.4387)) + (33.25 * (x3 - 0.747) * (x3 - 0.70965));
    double e3 = (3.0 * (x1 - 0.103645) * (x1 - 0.1091)) + (9.5 * (x2 - 0.8732) * (x2 - 0.8295399999999999)) + (30.0 * (x3 - 0.5269649999999999) * (x3 - 0.5547));
    double e4 = (0.095 * (x1 - 0.03815) * (x1 - 0.0362425)) + (10.0 * (x2 - 0.545585) * (x2 - 0.5743)) + (33.25 * (x3 - 0.8828) * (x3 - 0.83866));
    double exp1 = exp(-e1);
    double exp2 = exp(-e2);
    double exp3 = exp(-e3);
    double exp4 = exp(-e4);
    return -(1.0 * exp1 + 1.14 * exp2 + 3.0 * exp3 + 3.04 * exp4);
}

int main()
{
    double x1 = 0.5;
    double x2 = 0.6649999999999999;
    double x3 = 0.9;
    double result = 0.0;
    int count = 20000000;
    while (count--)
    {
        result = ex0(x1, x2, x3);
    }
    printf("%.13e\n", result);
    return 0;
}