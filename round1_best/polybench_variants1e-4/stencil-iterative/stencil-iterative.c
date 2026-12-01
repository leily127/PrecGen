#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int N = 2000;

/* 构造严格对角占优矩阵 (与上方 Gauss 代码完全一致，保证对照严谨) */
static void init_array (int n, long double *A, long double *b, long double *x, long double *y) {
  int i, j;
  long double fn = (long double)n;
  for (i = 0; i < n; i++) {
    x[i] = 0; y[i] = 0; b[i] = (i+1)/fn/2.0 + 4;
  }
  for (i = 0; i < n; i++) {
    long double row_sum = 0.0L;
    for (j = 0; j < n; j++) {
      if (i != j) {
        A[(((size_t)(i)) * (n) + (j))] = (long double)((i * j) % n) / n * 2.0L - 1.0L;
        row_sum += fabsl(A[(((size_t)(i)) * (n) + (j))]);
      }
    }
    A[(((size_t)(i)) * (n) + (i))] = row_sum + 1.0L;
  }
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

/* Jacobi 迭代法 */
static void kernel_ludcmp(int n, long double *A, long double *b, long double *x, long double *y) {
  int i, j, t;
  int max_iters = 500;
  for (t = 0; t < max_iters; t++) {
    /* 将上一轮的解存入辅助数组 y 中 */
    for (i = 0; i < n; i++) y[i] = x[i];
    
    /* 根据旧解并行计算新解 */
    for (i = 0; i < n; i++) {
      long double sum = 0;
      for (j = 0; j < n; j++) {
        if (i != j) {
          sum += A[(((size_t)(i)) * (n) + (j))] * y[j];
        }
      }
      x[i] = (b[i] - sum) / A[(((size_t)(i)) * (n) + (i))];
    }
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