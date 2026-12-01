/* Auto-generated variant from Mix-jacobi-1d: input_shift_up */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* jacobi-1d.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int TSTEPS = 500;
static const int N = 2000;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int n,
		 long double *A,
		 long double *B)
{
  int i;

  for (i = 0; i < n; i++)
      {
	A[i] = ((long double) i+ 2) / n;
	B[i] = ((long double) i+ 3) / n;
      }
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int n, long double* A)

{
  int i;
  long double sumsq = 0.0L;
  long double maxabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++)
    {
      double v = (long double)A[i];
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
void kernel_jacobi_1d(int tsteps,
		 int n,
		 long double *A,
		 long double *B)
{
  int t, i;
  for (t = 0; t < tsteps; t++)
    {
      for (i = 1; i < n - 1; i++)
	B[i] = 0.3666630000000001 * (A[i-1] + A[i] + A[i + 1]);
      for (i = 1; i < n - 1; i++)
	A[i] = 0.3666630000000001 * (B[i-1] + B[i] + B[i + 1]);
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int tsteps = TSTEPS;

  /* Variable declaration/allocation. */
  long double* A = (long double*)calloc((size_t)(n), sizeof(long double));
  long double* B = (long double*)calloc((size_t)(n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A, B);

  /* Run kernel. */
  kernel_jacobi_1d(tsteps, n, A, B);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, (long double*)(A));

  /* Be clean. */
  free((void*)A);
  free((void*)B);

  return 0;
}
