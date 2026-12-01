/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 * Louis-Noel Pouchet <pouchet.ohio-state.edu>
 * Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* lu.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int N = 2000;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. (完全保持原版不变) */
static
void init_array (int n,
		 long double *A)
{
  int i, j;

  for (i = 0; i < n; i++)
    {
      for (j = 0; j <= i; j++)
	A[(((size_t)(i)) * (n) + (j))]= (long double)(-j % n) / n + 1;
      for (j = i+1; j < n; j++) {
	A[(((size_t)(i)) * (n) + (j))]= 0;
      }
      A[(((size_t)(i)) * (n) + (i))]= 1;
    }

  /* Make the matrix positive semi-definite. */
  /* not necessary for LU, but using same code as cholesky */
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

/* DCE code. Must scan the entire live-out data. (完全保持原版不变) */
static
void print_array(int n,
		 long double *A)

{
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double diag_abs = 0.0L;
  for (i = 0; i < n; i++)
    {
      diag_abs += fabsl(A[(((size_t)(i)) * (n) + (i))]);
      for (j = 0; j < n; j++)
        {
          long double v = A[(((size_t)(i)) * (n) + (j))];
          sumsq += v * v;
          count += 1.0L;
        }
    }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (diag_abs / n + 1.0e-18L));
}

/* Main computational kernel. 
   保留了原有函数签名，内部逻辑完全替换为原地 LDU 分解算法 */
static
void kernel_lu(int n,
		 long double *A)
{
  int i, j, k;

  for (i = 0; i < n; i++) {
    
    /* 1. 计算对角线矩阵 D 的元素 (存储在 A[i][i]) */
    long double d_val = A[(((size_t)(i)) * (n) + (i))];
    for (k = 0; k < i; k++) {
        /* d_val -= L[i][k] * D[k][k] * U[k][i] */
        d_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (i))];
    }
    A[(((size_t)(i)) * (n) + (i))] = d_val;

    /* 2. 计算上三角 U (存储在 j > i 的位置) 和 下三角 L (存储在 j > i 的行的对应列 i 处) */
    for (j = i + 1; j < n; j++) {
        
        /* 计算 U[i][j] */
        long double u_val = A[(((size_t)(i)) * (n) + (j))];
        for (k = 0; k < i; k++) {
            u_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (j))];
        }
        A[(((size_t)(i)) * (n) + (j))] = u_val / d_val;

        /* 计算 L[j][i] */
        long double l_val = A[(((size_t)(j)) * (n) + (i))];
        for (k = 0; k < i; k++) {
            l_val -= A[(((size_t)(j)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (i))];
        }
        A[(((size_t)(j)) * (n) + (i))] = l_val / d_val;
    }
  }
}

/* main 函数完全保持原版不变 */
int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A);

  /* Run kernel. */
  kernel_lu (n, A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}