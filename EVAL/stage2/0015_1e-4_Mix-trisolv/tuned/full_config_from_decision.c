/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* trisolv.c: this file is part of PolyBench/C */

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


static void init_array_1(int n, double * L, double* x, long double * b)
{
  int i, j;

  for (i = 0; i < n; i++)
    {
      x[i] = - 999;
      b[i] =  i ;
      for (j = 0; j <= i; j++)
	L[(((size_t)(i)) * (n) + (j))]= (long double) (i+n-j+1)*2/n;
    }
}



/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int n, double* x)

{
  int i;
  double sumsq = 0.0L;
  double count = 0.0L;
  double maxabs = 0.0L;
  for (i = 0; i < n; i++)
    {
      double v = x[i];
      sumsq += v * v;
      if (fabsl(v) > maxabs)
        maxabs = fabsl(v);
      count += 1.0L;
    }
  printf("%.21Lg\n", sqrt(sumsq / count) / (maxabs + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */


static void kernel_trisolv_1(int n, double* L, double* x, long double * b)
{
  int i, j;
  for (i = 0; i < n; i++)
    {
      x[i] = b[i];
      for (j = 0; j <i; j++)
        x[i] -= L[(((size_t)(i)) * (n) + (j))]* x[j];
      x[i] = x[i] / L[(((size_t)(i)) * (n) + (i))];
    }
}



int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  double* L = (double*)calloc((size_t)(n) * (n), sizeof(double));
  double* x = (double*)calloc((size_t)(n), sizeof(double));
  long double* b = (long double*)calloc((size_t)(n), sizeof(long double));

  /* Initialize array(s). */
  init_array_1 (n, L, x, b);

  /* Run kernel. */
  kernel_trisolv_1 (n, L, x, b);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, x);

  /* Be clean. */
  free((void*)L);
  free((void*)x);
  free((void*)b);

  return 0;
}
