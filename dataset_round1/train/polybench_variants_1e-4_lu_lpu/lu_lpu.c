/**
 * LPU Solver (A = L * P * U)
 * Based on PolyBench/C ludcmp.c framework
 * Implements Algorithm 3 logic with full forward/backward substitution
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
  int i, j, s, col, row;
  
  /* 动态分配 L, U 及记录置换列索引的数组 */
  long double *L = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double *U = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  int *row_of_col = (int*)malloc((size_t)(n) * sizeof(int));

  /* 初始化 L 和 U 的对角线为 1 */
  for (i = 0; i < n; i++) {
    L[(((size_t)(i)) * (n) + (i))] = 1.0L;
    U[(((size_t)(i)) * (n) + (i))] = 1.0L;
    row_of_col[i] = -1;
  }

  /* 1. LPU 分解过程 (A 原地演变为广义置换矩阵 P) */
  for (i = 0; i < n; i++) {
    int k = -1;
    for (s = 0; s < n; s++) {
      if (A[(((size_t)(s)) * (n) + (i))] != 0.0L) {
        k = s; break;
      }
    }
    if (k == -1) continue; 
    
    row_of_col[i] = k; /* 记录 P 矩阵在第 i 列的非零元素所在的行 k */

    for (j = k + 1; j < n; j++) {
      long double l_val = A[(((size_t)(j)) * (n) + (i))] / A[(((size_t)(k)) * (n) + (i))];
      L[(((size_t)(j)) * (n) + (i))] = l_val;
      for (col = 0; col < n; col++) {
         A[(((size_t)(j)) * (n) + (col))] -= l_val * A[(((size_t)(k)) * (n) + (col))];
      }
    }

    for (j = i + 1; j < n; j++) {
      long double u_val = A[(((size_t)(k)) * (n) + (j))] / A[(((size_t)(k)) * (n) + (i))];
      U[(((size_t)(i)) * (n) + (j))] = u_val;
      for (row = 0; row < n; row++) {
         A[(((size_t)(row)) * (n) + (j))] -= u_val * A[(((size_t)(row)) * (n) + (i))];
      }
    }
  }

  /* 2. 解 L * z = b (结果暂存 y) */
  for (i = 0; i < n; i++) {
      long double sum = 0.0L;
      for (j = 0; j < i; j++) {
          sum += L[(((size_t)(i)) * (n) + (j))] * y[j];
      }
      y[i] = b[i] - sum;
  }

  /* 3. 解 P * w = z (利用置换矩阵特性，暂存 w 于 x 中)
        对于每一列 i，非零元素位于 row_k，方程为 P_{row_k, i} * w_i = y_{row_k} */
  for (i = 0; i < n; i++) {
      int k = row_of_col[i];
      x[i] = y[k] / A[(((size_t)(k)) * (n) + (i))];
  }

  /* 4. 解 U * x_final = w (其中 w 现存于 x 中) */
  for (i = n - 1; i >= 0; i--) {
      long double sum = 0.0L;
      for (j = i + 1; j < n; j++) {
          sum += U[(((size_t)(i)) * (n) + (j))] * x[j];
      }
      x[i] = x[i] - sum; /* x[i] 原始值就是 w_i */
  }

  /* 释放内存 */
  free(L); free(U); free(row_of_col);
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