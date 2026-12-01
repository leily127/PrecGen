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

/* Array initialization. (完全保持原样) */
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

/* DCE code. Must scan the entire live-out data. (完全保持原样) */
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

/* Main computational kernel. 修改为 ILUT 逻辑，保持函数名不变 */
static
void kernel_lu(int n,
		 long double *A)
{
  int i, j, k;
  /* 局部定义截断阈值，确保不破坏外部接口 */
  long double tau = 1e-4L; 

  for (i = 0; i < n; i++) {
    
    /* 求解 L 矩阵部分 (j < i) */
    for (j = 0; j < i; j++) {
       long double l_val = A[(((size_t)(i)) * (n) + (j))];
       for (k = 0; k < j; k++) {
          /* 规避零元素的无效计算 */
          if (A[(((size_t)(i)) * (n) + (k))] != 0.0L && A[(((size_t)(k)) * (n) + (j))] != 0.0L) {
              l_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (j))];
          }
       }
       l_val /= A[(((size_t)(j)) * (n) + (j))];
       
       /* 应用 ILUT 丢弃规则 */
       if (fabsl(l_val) < tau) {
           A[(((size_t)(i)) * (n) + (j))] = 0.0L;
       } else {
           A[(((size_t)(i)) * (n) + (j))] = l_val;
       }
    }
    
    /* 求解 U 矩阵部分 (j >= i) */
   for (j = i; j < n; j++) {
       long double u_val = A[(((size_t)(i)) * (n) + (j))];
       for (k = 0; k < i; k++) {
          /* 规避零元素的无效计算 */
          if (A[(((size_t)(i)) * (n) + (k))] != 0.0L && A[(((size_t)(k)) * (n) + (j))] != 0.0L) {
              u_val -= A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(k)) * (n) + (j))];
          }
       }
       
       /* 应用 ILUT 丢弃规则，严格保护对角线元素 (i == j) 不被丢弃 */
       if (i != j && fabsl(u_val) < tau) {
           A[(((size_t)(i)) * (n) + (j))] = 0.0L;
       } else {
           A[(((size_t)(i)) * (n) + (j))] = u_val;
       }
    }
  }
}

/* main 函数完全保持原样 */
int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A);

  /* Run kernel. 此时调用的是我们改造过的 ILU 核 */
  kernel_lu (n, A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}