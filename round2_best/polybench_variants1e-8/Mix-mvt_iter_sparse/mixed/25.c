/* Auto-generated variant from Mix-mvt: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* mvt.c: this file is part of PolyBench/C */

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
static
void init_array(int n,
		 double *x1,
		 double *x2,
		 double *y_1,
		 double *y_2,
		 double *A)
{
  int i, j;

  for (i = 0; i < n; i++)
    {
      x1[i] = (double) (i % n) / n;
      x2[i] = (double) ((i + 1) % n) / n;
      y_1[i] = (double) ((i + 3) % n) / n;
      y_2[i] = (double) ((i + 4) % n) / n;
      for (j = 0; j < n; j++)
	A[(((size_t)(i)) * (n) + (j))]= (double) (i*j % n) / n;
    }
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int n,
		 double *x1,
		 double *x2)

{
  int i;
  long double sumsq = 0.0L;
  long double maxabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++) {
    long double v1 = (long double)x1[i];
    long double v2 = (long double)x2[i];
    sumsq += v1 * v1 + v2 * v2;
    if (fabsl(v1) > maxabs)
      maxabs = fabsl(v1);
    if (fabsl(v2) > maxabs)
      maxabs = fabsl(v2);
    count += 2.0L;
  }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (maxabs + 1.0e-18L));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_mvt(int n,
		 double *x1,
		 double *x2,
		 double *y_1,
		 double *y_2,
		 double *A)
{
  int i, j;
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      x1[i] = x1[i] + A[(((size_t)(i)) * (n) + (j))]* y_1[j];
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      x2[i] = x2[i] + A[(((size_t)(j)) * (n) + (i))]* y_2[j];
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  double* A = (double*)calloc((size_t)(n) * (n), sizeof(double));
  double* x1 = (double*)calloc((size_t)(n), sizeof(double));
  double* x2 = (double*)calloc((size_t)(n), sizeof(double));
  double* y_1 = (double*)calloc((size_t)(n), sizeof(double));
  double* y_2 = (double*)calloc((size_t)(n), sizeof(double));

  /* Initialize array(s). */
  init_array (n,
	      x1,
	      x2,
	      y_1,
	      y_2,
	      A);

  /* Run kernel. */
  kernel_mvt (n,
	      x1,
	      x2,
	      y_1,
	      y_2,
	      A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, x1, x2);

  /* Be clean. */
  free((void*)A);
  free((void*)x1);
  free((void*)x2);
  free((void*)y_1);
  free((void*)y_2);

  return 0;
}
