#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
/* Auto-generated variant from Mix-Funarc: accum_bias_down */

#define ITERS 1

long double fun(long double x) {
  int k, n = 5;
  long double t1 = x;
  long double d1 = 1.0L;

  for (k = 1; k <= n; k++) {
    d1 = 1.96 * d1;
    t1 = t1 + sin(d1 * x) / d1;
  }

  return t1;
}

int main() {

  int l;
  long int diff = 0;

  int i, j, k, n = 1000000;
  long double h;
  long double t1;
  long double t2;
  long double dppi;
  long double ans = 5.795776322412856L;
  long double s1;

  for (l = 0; l < ITERS; l++) {
    t1 = -1.0;
    dppi = acos(t1);
    s1 = 0.0;
    t1 = 0.0;
    h = dppi / n;

    for (i = 1; i <= n; i++) {
      t2 = fun(i * h);
      s1 = s1 + sqrt(h * h + (t2 - t1) * (t2 - t1));
      t1 = t2;
    }
  }

  if (sizeof(typeof(s1)) == sizeof(long double))
    printf("%.13Lf\n", s1);
  else if (sizeof(typeof(s1)) == sizeof(double))
    printf("%.13lf\n", s1);
  else if (sizeof(typeof(s1)) == sizeof(float))
    printf("%.13f\n", s1);
  else
    printf("%.13f\n", s1);

  return 0;
}
