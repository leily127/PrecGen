#include <math.h>
#include <stdio.h>

struct cheb_series_struct {
  double *c;   /* coefficients                */
  int order;  /* order of expansion         */
  double a;    /* lower interval point       */
  double b;    /* upper interval point       */
};
typedef struct cheb_series_struct cheb_series;

static double synchrotron1_data[13] = {
    30.364682982501076273,
    17.079395277408394574,
    4.560132133545072889,
    0.549281246730419979,
    0.372976075069301172e-01,
    0.161362430201041242e-02,
    0.481916772120371e-04,
    0.10512425288938e-05,
    0.174638504670e-07,
    0.22815486544e-09,
    0.240443082e-11,
    0.2086588e-13,
    0.15167e-15f};
static cheb_series synchrotron1_cs = {
    synchrotron1_data,
    12,
    -1.0, 1.0f};

static inline void cheb_eval(const cheb_series *cs, const double x, double *val, double *err) {
  int j;
  double d = 0.0;
  double dd = 0.0;

  double y = (2.0 * x - cs->a - cs->b) / (cs->b - cs->a);
  double y2 = 2.0 * y;

  double e = 0.0;

  for (j = cs->order; j >= 1; j--) {
    double temp = d;
    d = y2 * d - dd + cs->c[j];
    e += fabsf(y2 * temp) + fabsf(dd) + fabsf(cs->c[j]);
    dd = temp;
  }

  {
    double temp = d;
    d = y * d - dd + 0.5 * cs->c[0];
    e += fabsf(y * temp) + fabsf(dd) + 0.5 * fabsf(cs->c[0]);
  }

  *val = d;
  *err = 1e-7 * e + fabsf(cs->c[cs->order]);
}

double gsl_sf_synchrotron_2(double x) {
  if (x < 0.0f) return NAN;

  if (x <= 4.0f) {
    const double px = powf(x, 1.0 / 3.0);
    const double px5 = powf(px, 5);
    const double t = x * x / 8.0 + 1.0;
    double cheb1_val, cheb1_err;
    cheb_eval(&synchrotron1_cs, t, &cheb1_val, &cheb1_err);

    return px * cheb1_val - px5 * cheb1_val;
  } else {
    return 0.0;
  }
}

int main() {
  double x = 2.0;
  double result = 0.0;

  int count = 1000000;
  while (count--) {
    result = gsl_sf_synchrotron_2(x);
  }

  printf("%.13e\n", (double)result);
  return 0;
}