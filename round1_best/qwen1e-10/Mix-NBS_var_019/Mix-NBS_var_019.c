#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include <inttypes.h>
#include <time.h>
#include <stdbool.h>

#define TRUE 1
#define FALSE 0

// Variant: Mixed-Precision Design (Strategy D)
double ex0_mixed(double x0, double y0, double z0, double vx0, double vy0, double vz0)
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
        // MIXED_PRECISION_CANDIDATE: Use single-precision for distance calculation
        double distance = sqrt((x * x) + (y * y) + (z * z));
        double mag = (double)dt / ((double)(distance * distance) * (double)distance);
        
        double vxNew = vx - (float)((double)x * solarMass * mag);
        double x_1 = x + (float)(dt * (double)vxNew);

        double distance_2 = sqrt((x * x) + (y * y) + (z * z));
        double mag_3 = (double)dt / ((double)(distance_2 * distance_2) * (double)distance_2);
        double vyNew = vy - (float)((double)y * solarMass * mag_3);
        double y_4 = y + (float)(dt * (double)vyNew);

        double distance_5 = sqrt((x * x) + (y * y) + (z * z));
        double mag_6 = (double)dt / ((double)(distance_5 * distance_5) * (double)distance_5);
        double vzNew = vz - (float)((double)z * solarMass * mag_6);
        double z_7 = z + (float)(dt * (double)vzNew);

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
    double result = 0;
    int count = 50000;
    while (count--)
    {
        result = (double)ex0_mixed(x0, y0, z0, vx0, vy0, vz0);
    }
    printf("%.13e", result);
    return 0;
}