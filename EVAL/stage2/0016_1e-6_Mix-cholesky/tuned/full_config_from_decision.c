/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* cholesky.c: this file is part of PolyBench/C */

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

/* Array initialization. */


static void init_array_1(int n, double* A)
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
  double* B = (double*)calloc((size_t)(n) * (n), sizeof(double));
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



/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int n, double* A)

{
  int i, j;
  double sumsq = 0.0L;
  double count = 0.0L;
  double diag_abs = 0.0L;
  for (i = 0; i < n; i++)
    {
      diag_abs += fabsl(A[(((size_t)(i)) * (n) + (i))]);
      for (j = 0; j <= i; j++)
        {
          double v = A[(((size_t)(i)) * (n) + (j))];
          sumsq += v * v;
          count += 1.0L;
        }
    }
  printf("%.21Lg\n", sqrt(sumsq / count) / (diag_abs / n + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */


static void kernel_cholesky_1(int n, double * A)
{
  int i, j, k;
  for (i = 0; i < n; i++) {
     //j<i
     for (j = 0; j < i; j++) {
        for (k = 0; k < j; k++) {
           A[(((size_t)(i)) * (n) + (j))]-= A[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(j)) * (n) + (k))];
        }
        A[(((size_t)(i)) * (n) + (j))]/= A[(((size_t)(j)) * (n) + (j))];
     }
     // i==j case
     for (k = 0; k < i; k++) {
        A[(((size_t)(i)) * (n) + (i))]-= A[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(i)) * (n) + (k))];
     }
     A[(((size_t)(i)) * (n) + (i))]= sqrtl(A[(((size_t)(i)) * (n) + (i))]);
  }
}



int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  double* A = (double*)calloc((size_t)(n) * (n), sizeof(double));

  /* Initialize array(s). */
  init_array_1 (n, A);

  /* Run kernel. */
  kernel_cholesky_1 (n, A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}
