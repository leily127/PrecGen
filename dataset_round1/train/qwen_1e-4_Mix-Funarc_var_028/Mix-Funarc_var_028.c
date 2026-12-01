#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define ITERS 1

double fun(double x) {
  int k, n = 5;
  double t1 = x;
  double d1 = 1.0;

  for (k = 1; k <= n; k++) {
    d1 = 2.0 * d1;
    t1 = t1 + sin(d1 * x) / d1; // MIXED_PRECISION_CANDIDATE
  }

  return t1;
}

int main() {

  int l;
  long int diff = 0;

  int i, j, k, n = 1000000;
  double h;
  double t1;
  double t2;
  double dppi;
  double ans = 5.795776322412856;
  double s1;

  for (l = 0; l < ITERS; l++) {
    t1 = -1.0;
    dppi = acos(t1);
    s1 = 0.0;
    t1 = 0.0;
    h = dppi / n;

    for (i = 1; i <= n; i++) {
      t2 = fun(i * h);
      s1 = s1 + sqrt(h * h + (t2 - t1) * (t2 - t1)); // MIXED_PRECISION_CANDIDATE
      t1 = t2;
    }
  }

  if (sizeof(typeof(s1)) == sizeof(long double))
    printf("%.13Lf\n", (long double)s1);
  else if (sizeof(typeof(s1)) == sizeof(double))
    printf("%.13lf\n", (double)s1);
  else if (sizeof(typeof(s1)) == sizeof(float))
    printf("%.13f\n", s1);
  else
    printf("%.13f\n", (float)s1);

  return 0;
}