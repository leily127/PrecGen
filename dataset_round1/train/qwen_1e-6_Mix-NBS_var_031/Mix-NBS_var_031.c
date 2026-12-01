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
    double i = 0.0;
    int tmp = i < 100.0;
    while (tmp)
    {
        double distance = sqrt((x * x) + (y * y) + (z * z));
        double mag = dt / ((distance * distance) * distance);
        double vxNew = vx - ((x * solarMass) * mag);
        double x_1 = x + (dt * vxNew);
        
        // MIXED_PRECISION_CANDIDATE: Distance computation can tolerate lower precision
        double distance_2 = sqrt((x * x) + (y * y) + (z * z));
        double mag_3 = dt / ((distance_2 * distance_2) * distance_2);
        double vyNew = vy - ((y * solarMass) * mag_3);
        double y_4 = y + (dt * vyNew);
        
        // MIXED_PRECISION_CANDIDATE: Z-axis computations are less critical for accuracy
        double distance_5 = sqrt((x * x) + (y * y) + (z * z));
        double mag_6 = dt / ((distance_5 * distance_5) * distance_5);
        double vzNew = vz - ((z * solarMass) * mag_6);
        double z_7 = z + (dt * vzNew);
        
        // MIXED_PRECISION_CANDIDATE: Iteration variable can be in float
        double i_17 = i + 1.0;
        x = x_1;
        y = y_4;
        z = z_7;
        vx = vxNew;
        vy = vyNew;
        vz = vzNew;
        i = i_17;
        tmp = i < 100.0;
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
        result = (double)ex0(x0, y0, z0, vx0, vy0, vz0);
    }
    printf("%.13e", result);
    return 0;
}