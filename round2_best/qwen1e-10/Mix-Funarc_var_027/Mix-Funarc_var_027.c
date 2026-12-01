#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define ITERS 1

long double fun(long double x) {
  int k, n = 5;
  long double t1 = x;
  long double d1 = 1.0L;

  for (k = 1; k <= n; k++) {
    d1 = 2.0 * d1;
    t1 = t1 + sinl(d1 * x) / d1;
  }

  return t1;
}

long double compute_arc_length(int n, long double h, long double dppi) {
  long double t1 = 0.0L;
  long double t2 = 0.0L;
  long double s1 = 0.0L;

  for (int i = 1; i <= n; i++) {
    t2 = fun(i * h);
    s1 += sqrtl(h * h + (t2 - t1) * (t2 - t1));
    t1 = t2;
  }

  return s1;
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
    t1 = -1.0L;
    dppi = acosl(t1);
    h = dppi / n;
    s1 = compute_arc_length(n, h, dppi);
  }

  if (sizeof(typeof(s1)) == sizeof(long double))
    printf("%.17Le\n", s1);
  else if (sizeof(typeof(s1)) == sizeof(double))
    printf("%.17lf\n", s1);
  else if (sizeof(typeof(s1)) == sizeof(float))
    printf("%.17f\n", s1);
  else
    printf("%.17f\n", s1);

  return 0;
}