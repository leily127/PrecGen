#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int N = 2000;

/* 构造严格对角占优矩阵 */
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
        /* 确定性伪随机生成非对角线元素，范围在 [-1, 1] 之间 */
        A[(((size_t)(i)) * (n) + (j))] = (long double)((i * j) % n) / n * 2.0L - 1.0L;
        row_sum += fabsl(A[(((size_t)(i)) * (n) + (j))]);
      }
    }
    /* 强制主对角线元素严格大于非对角元绝对值之和 */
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

/* 基础 Gauss 消元 (无选主元) */
static void kernel_ludcmp(int n, long double *A, long double *b, long double *x, long double *y) {
  int i, j, k;
  /* 前向消元 */
  for (i = 0; i < n; i++) {
    for (j = i + 1; j < n; j++) {
      long double factor = A[(((size_t)(j)) * (n) + (i))] / A[(((size_t)(i)) * (n) + (i))];
      for (k = i; k < n; k++) {
        A[(((size_t)(j)) * (n) + (k))] -= factor * A[(((size_t)(i)) * (n) + (k))];
      }
      b[j] -= factor * b[i];
    }
  }
  /* 后向替换 */
  for (i = n - 1; i >= 0; i--) {
    long double sum = 0;
    for (j = i + 1; j < n; j++) {
      sum += A[(((size_t)(i)) * (n) + (j))] * x[j];
    }
    x[i] = (b[i] - sum) / A[(((size_t)(i)) * (n) + (i))];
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