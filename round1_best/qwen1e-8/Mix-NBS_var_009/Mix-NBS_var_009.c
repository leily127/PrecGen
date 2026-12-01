#include <math.h>
#include <stdio.h>

double ex0(double x0, double y0, double z0, double vx0, double vy0, double vz0)
{
    double dt = 0.1;
    double solarMass = 39.47841760435743;
    double x = x0;
    double y = y0;
    double z = z0;
    double vx = vx0;
    double vy = vy0;
    double vz = vz0;
    int i = 0;

    while (i < 100)
    {
        double distance = sqrt(x * x + y * y + z * z);
        double mag = dt / (distance * distance * distance);

        // MIXED_PRECISION_CANDIDATE
        double ax = -x * solarMass / (distance * distance);
        double ay = -y * solarMass / (distance * distance);
        double az = -z * solarMass / (distance * distance);

        vx += ax * dt;
        vy += ay * dt;
        vz += az * dt;

        x += vx * dt;
        y += vy * dt;
        z += vz * dt;

        i++;
    }

    return x;
}

int main()
{
    double x0 = 1.0;
    double y0 = 0.0;
    double z0 = 0.0;
    double vx0 = 0.0;
    double vy0 = 1.0;
    double vz0 = 0.0;
    double result = 0.0;
    int count = 50000;

    while (count--)
    {
        result = ex0(x0, y0, z0, vx0, vy0, vz0);
    }

    printf("%.13e", (double)result);
    return 0;
}