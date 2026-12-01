/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 * Louis-Noel Pouchet <pouchet.ohio-state.edu>
 * Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* svd.c: this file is part of PolyBench/C */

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
   One-sided Jacobi SVD (Hestenes Method) */
static
void kernel_svd(int n,
     long double *A)
{
  int i, j, k, sweep;
  int MAX_SWEEPS = 10;          /* 最大扫描次数 */
  long double EPS = 1e-14L;     /* 正交化容差阈值 */

  for (sweep = 0; sweep < MAX_SWEEPS; sweep++) {
    int converged = 1;

    /* 遍历所有列对 (j, k) */
    for (j = 0; j < n - 1; j++) {
      for (k = j + 1; k < n; k++) {
        
        long double alpha = 0.0L;
        long double beta = 0.0L;
        long double gamma = 0.0L;

        /* 计算两列的内积与各自的二范数平方 */
        for (i = 0; i < n; i++) {
          long double A_ij = A[(((size_t)(i)) * (n) + (j))];
          long double A_ik = A[(((size_t)(i)) * (n) + (k))];
          alpha += A_ij * A_ij;
          beta  += A_ik * A_ik;
          gamma += A_ij * A_ik;
        }

        /* 检查两列是否已经正交 */
        if (fabsl(gamma) > EPS * sqrtl(alpha * beta)) {
          converged = 0;
          
          /* 计算 Jacobi 旋转参数 (Givens 角度推导) */
          long double zeta = (beta - alpha) / (2.0L * gamma);
          long double t;
          if (zeta > 0.0L) {
            t = 1.0L / (zeta + sqrtl(1.0L + zeta * zeta));
          } else {
            t = -1.0L / (-zeta + sqrtl(1.0L + zeta * zeta));
          }
          
          long double c = 1.0L / sqrtl(1.0L + t * t);
          long double s = c * t;

          /* 对第 j 列和第 k 列应用平面旋转 */
          for (i = 0; i < n; i++) {
            long double A_ij = A[(((size_t)(i)) * (n) + (j))];
            long double A_ik = A[(((size_t)(i)) * (n) + (k))];
            A[(((size_t)(i)) * (n) + (j))] = c * A_ij - s * A_ik;
            A[(((size_t)(i)) * (n) + (k))] = s * A_ij + c * A_ik;
          }
        }
      }
    }
    
    /* 如果所有列都已经相互正交，提前退出迭代 */
    if (converged) {
      break;
    }
  }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A);

  /* Run kernel. 
     注意：这里函数名替换为 kernel_svd，传参保持不变 */
  kernel_svd (n, A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}