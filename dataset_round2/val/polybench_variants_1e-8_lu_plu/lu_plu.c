#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int N = 2000;

static void init_array (int n, long double *A, long double *b, long double *x, long double *y) {
  int i, j;
  long double fn = (long double)n;
  for (i = 0; i < n; i++) {
    x[i] = 0; y[i] = 0; b[i] = (i+1)/fn/2.0 + 4;
  }
  for (i = 0; i < n; i++) {
    for (j = 0; j <= i; j++) A[(((size_t)(i)) * (n) + (j))]= (long double)(-j % n) / n + 1;
    for (j = i+1; j < n; j++) A[(((size_t)(i)) * (n) + (j))]= 0;
    A[(((size_t)(i)) * (n) + (i))]= 1;
  }
  int r,s,t;
  long double *B = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  for (r = 0; r < n; ++r) for (s = 0; s < n; ++s) B[(((size_t)(r)) * (n) + (s))]= 0;
  for (t = 0; t < n; ++t) for (r = 0; r < n; ++r) for (s = 0; s < n; ++s)
    B[(((size_t)(r)) * (n) + (s))]+= A[(((size_t)(r)) * (n) + (t))]* A[(((size_t)(s)) * (n) + (t))];
  for (r = 0; r < n; ++r) for (s = 0; s < n; ++s)
    A[(((size_t)(r)) * (n) + (s))]= B[(((size_t)(r)) * (n) + (s))];
  free((void*)B);
}

static void print_array(int n, long double *x) {
  int i;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double maxabs = 0.0L;
  for (i = 0; i < n; i++) {
    long double v = x[i];
    sumsq += v * v;
    if (fabsl(v) > maxabs) maxabs = fabsl(v);
    count += 1.0L;
  }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (maxabs + 1.0e-18L));
}

static void kernel_ludcmp(int n, long double *A, long double *b, long double *x, long double *y) {
  int i, j, k;
  for (i = 0; i < n; i++) {
    int p = i;
    for (k = i + 1; k < n; k++) {
      if (fabsl(A[(((size_t)(k)) * (n) + (i))]) > fabsl(A[(((size_t)(p)) * (n) + (i))])) p = k;
    }
    if (p != i) {
      for (k = 0; k < n; k++) {
        long double tmp = A[(((size_t)(i)) * (n) + (k))];
        A[(((size_t)(i)) * (n) + (k))] = A[(((size_t)(p)) * (n) + (k))];
        A[(((size_t)(p)) * (n) + (k))] = tmp;
      }
      long double tb = b[i]; b[i] = b[p]; b[p] = tb;
    }
    for (j = i + 1; j < n; j++) {
      A[(((size_t)(j)) * (n) + (i))] /= A[(((size_t)(i)) * (n) + (i))];
      for (k = i + 1; k < n; k++) {
        A[(((size_t)(j)) * (n) + (k))] -= A[(((size_t)(j)) * (n) + (i))] * A[(((size_t)(i)) * (n) + (k))];
      }
    }
  }
  for (i = 0; i < n; i++) {
    long double sum = 0;
    for (j = 0; j < i; j++) sum += A[(((size_t)(i)) * (n) + (j))] * y[j];
    y[i] = b[i] - sum;
  }
  for (i = n - 1; i >= 0; i--) {
    long double sum = 0;
    for (j = i + 1; j < n; j++) sum += A[(((size_t)(i)) * (n) + (j))] * x[j];
    x[i] = (y[i] - sum) / A[(((size_t)(i)) * (n) + (i))];
  }
}

int main(void) {
  int n = N;
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double *b = (long double*)calloc((size_t)(n), sizeof(long double));
  long double *x = (long double*)calloc((size_t)(n), sizeof(long double));
  long double *y = (long double*)calloc((size_t)(n), sizeof(long double));
  init_array (n, A, b, x, y);
  kernel_ludcmp (n, A, b, x, y);
  print_array(n, x);
  free((void*)A); free((void*)b); free((void*)x); free((void*)y);
  return 0;
}