/**
 * LDU Solver (A = L * D * U)
 * Based on PolyBench/C ludcmp.c framework
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int N = 2000;

static
void init_array (int n,
     long double *A,
     long double *b,
     long double *x,
     long double *y)
{
  int i, j;
  long double fn = (long double)n;

  for (i = 0; i < n; i++)
    {
      x[i] = 0;
      y[i] = 0;
      b[i] = (i+1)/fn/2.0 + 4;
    }

  for (i = 0; i < n; i++)
    {
      for (j = 0; j <= i; j++)
  A[(((size_t)(i)) * (n) + (j))]= (long double)(-j % n) / n + 1;
      for (j = i+1; j < n; j++) {
  A[(((size_t)(i)) * (n) + (j))]= 0;
      }
      A[(((size_t)(i)) * (n) + (i))]= 1;
    }

  int r,s,t;
  long double *B = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  for (r = 0; r < n; ++r)
    for (s = 0; s < n; ++s)
      B[(((size_t)(r)) * (n) + (s))]= 0;
  for (t = 0; t < n; ++t)
    for (r = 0; r < n; ++r)
      for (s = 0; s < n; ++s)
  B[(((size_t)(r)) * (n) + (s))]+= A[(((size_t)(r)) * (n) + (t))]* A[(((size_t)(s)) * (n) + (t))];
    for (r = 0; r < n; ++r)
      for (s = 0; s < n; ++s)
  A[(((size_t)(r)) * (n) + (s))]= B[(((size_t)(r)) * (n) + (s))];
  free((void*)B);
}

static
void print_array(int n,
     long double *x)
{
  int i;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double maxabs = 0.0L;
  for (i = 0; i < n; i++)
    {
      long double v = x[i];
      sumsq += v * v;
      if (fabsl(v) > maxabs)
        maxabs = fabsl(v);
      count += 1.0L;
    }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (maxabs + 1.0e-18L));
}

static
void kernel_ludcmp(int n,
     long double *A,
     long double *b,
     long double *x,
     long double *y)
{
  int i, j, k;

  /* 1. LDU 原地分解 (A = L * D * U) */
  for (i = 0; i < n; i++) {
    /* 计算对角线 D 矩阵元素 */
    long double d_val = A[(((size_t)(i)) * (n) + (i))];
    for (k = 0; k < i; k++) {
        d_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (i))];
    }
    A[(((size_t)(i)) * (n) + (i))] = d_val;

    /* 计算 U 矩阵和 L 矩阵的元素 */
    for (j = i + 1; j < n; j++) {
        long double u_val = A[(((size_t)(i)) * (n) + (j))];
        for (k = 0; k < i; k++) {
            u_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (j))];
        }
        A[(((size_t)(i)) * (n) + (j))] = u_val / d_val; /* U的对角线隐含为1 */

        long double l_val = A[(((size_t)(j)) * (n) + (i))];
        for (k = 0; k < i; k++) {
            l_val -= A[(((size_t)(j)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (i))];
        }
        A[(((size_t)(j)) * (n) + (i))] = l_val / d_val; /* L的对角线隐含为1 */
    }
  }

  /* 2. 解 L * z = b (结果存入 y) */
  for (i = 0; i < n; i++) {
     long double sum = 0.0L;
     for (j = 0; j < i; j++)
        sum += A[(((size_t)(i)) * (n) + (j))] * y[j];
     y[i] = b[i] - sum; /* L 的对角线为 1 */
  }

  /* 3. 解 D * w = z (原地修改 y) */
  for (i = 0; i < n; i++) {
      y[i] = y[i] / A[(((size_t)(i)) * (n) + (i))];
  }

  /* 4. 解 U * x = w (其中 w 现存于 y 中) */
  for (i = n - 1; i >= 0; i--) {
     long double sum = 0.0L;
     for (j = i + 1; j < n; j++)
        sum += A[(((size_t)(i)) * (n) + (j))] * x[j];
     x[i] = y[i] - sum; /* U 的对角线为 1 */
  }
}

int main(void)
{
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