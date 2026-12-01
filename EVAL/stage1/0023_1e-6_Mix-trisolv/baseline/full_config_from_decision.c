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
static
void init_array(int n,
		 long double *L,
		 long double *x,
		 long double *b)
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

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_trisolv(int n,
		 long double *L,
		 long double *x,
		 long double *b)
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
  long double* L = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double* x = (long double*)calloc((size_t)(n), sizeof(long double));
  long double* b = (long double*)calloc((size_t)(n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, L, x, b);

  /* Run kernel. */
  kernel_trisolv (n, L, x, b);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, x);

  /* Be clean. */
  free((void*)L);
  free((void*)x);
  free((void*)b);

  return 0;
}
