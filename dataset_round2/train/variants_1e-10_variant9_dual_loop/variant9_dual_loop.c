#include <math.h>
#include <stdio.h>

/* Variant 9: Dual-loop PID (position + velocity). */

int main(void) {
    double pos = 0.0, vel = 0.0;
    double kp = 1.0, kv = 0.5;
    double dt = 0.1;
    double acc = 0.0;
    for (int i = 0; i < 100000; ++i) {
        double pos_err = 10.0 - pos;
        double vel_err = 0.0 - vel;
        double u = kp * pos_err + kv * vel_err;
        vel += dt * u;
        pos += dt * vel;
        acc += pos + vel;
    }
    printf("%.13e\n", acc);
    return 0;
}
