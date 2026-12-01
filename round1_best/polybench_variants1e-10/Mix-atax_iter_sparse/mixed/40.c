/* Auto-generated variant from Mix-atax: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* atax.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int M = 1900;
static const int N = 2100;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int m,
		 int n,
		 double *A,
		 double *x)
{
  int i, j;
  double fn;
  fn = (double)n;

  for (i = 0; i < n; i++)
      x[i] = 1 + (i / fn);
  for (i = 0; i < m; i++)
    for (j = 0; j < n; j++)
      A[(((size_t)(i)) * (n) + (j))]= (double) ((i+j) % n) / (5*m);
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int n,
		 double *y)

{
  int i;
  long double sumsq = 0.0L;
  long double maxabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++)
    {
      long double v = (long double)y[i];
      sumsq += v * v;
      if (fabsl(v) > maxabs)
        maxabs = fabsl(v);
      count += 1.0L;
    }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (maxabs + 1.0e-18L));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_atax(int m,
		 int n,
		 double *A,
		 double *x,
		 double *y,
		 double *tmp)
{
  int i, j;
  for (i = 0; i < n; i++)
    y[i] = 0;
  for (i = 0; i < m; i++)
    {
      tmp[i] = 0.0;
      for (j = 0; j < n; j++)
	tmp[i] = tmp[i] + A[(((size_t)(i)) * (n) + (j))]* x[j];
      for (j = 0; j < n; j++)
	y[j] = y[j] + A[(((size_t)(i)) * (n) + (j))]* tmp[i];
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int m = M;
  int n = N;

  /* Variable declaration/allocation. */
  double* A = (double*)calloc((size_t)(m) * (n), sizeof(double));
  double* x = (double*)calloc((size_t)(n), sizeof(double));
  double* y = (double*)calloc((size_t)(n), sizeof(double));
  double* tmp = (double*)calloc((size_t)(m), sizeof(double));

  /* Initialize array(s). */
  init_array (m, n, A, x);

  /* Run kernel. */
  kernel_atax (m, n,
	       A,
	       x,
	       y,
	       tmp);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, y);

  /* Be clean. */
  free((void*)A);
  free((void*)x);
  free((void*)y);
  free((void*)tmp);

  return 0;
}
