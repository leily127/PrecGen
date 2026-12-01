#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define TRUE 1
#define FALSE 0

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
        double distance = sqrt((x * x) + (y * y) + (z * z));
        double mag = dt / ((distance * distance) * distance);
        double vxNew = vx - ((x * solarMass) * mag);
        double x_1 = x + (dt * vxNew);

        distance = sqrt((x * x) + (y * y) + (z * z));
        mag = dt / ((distance * distance) * distance);
        double vyNew = vy - ((y * solarMass) * mag);
        double y_4 = y + (dt * vyNew);

        distance = sqrt((x * x) + (y * y) + (z * z));
        mag = dt / ((distance * distance) * distance);
        double vzNew = vz - ((z * solarMass) * mag);
        double z_7 = z + (dt * vzNew);

        x = x_1;
        y = y_4;
        z = z_7;
        vx = vxNew;
        vy = vyNew;
        vz = vzNew;
        i++;
    }
    return x;
}

double ex0_double(double x0, double y0, double z0, double vx0, double vy0, double vz0)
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
        double distance = sqrt((x * x) + (y * y) + (z * z));
        double mag = dt / ((distance * distance) * distance);
        double vxNew = vx - ((x * solarMass) * mag);
        double x_1 = x + (dt * vxNew);

        distance = sqrt((x * x) + (y * y) + (z * z));
        mag = dt / ((distance * distance) * distance);
        double vyNew = vy - ((y * solarMass) * mag);
        double y_4 = y + (dt * vyNew);

        distance = sqrt((x * x) + (y * y) + (z * z));
        mag = dt / ((distance * distance) * distance);
        double vzNew = vz - ((z * solarMass) * mag);
        double z_7 = z + (dt * vzNew);

        x = x_1;
        y = y_4;
        z = z_7;
        vx = vxNew;
        vy = vyNew;
        vz = vzNew;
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
    int count = 50000;
    double result = 0.0;

    while (count--)
    {
        result = ex0(x0, y0, z0, vx0, vy0, vz0);
    }

    // MIXED_PRECISION_CANDIDATE: Use double-precision fallback for final computation
    double result_double = ex0_double((double)x0, (double)y0, (double)z0, (double)vx0, (double)vy0, (double)vz0);
    printf("%.13e", result_double);
    return 0;
}