/* Auto-generated variant from Mix-jacobi-2d: input_shift_down */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* jacobi-2d.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int TSTEPS = 500;
static const int N = 1300;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int n,
		 long double *A,
		 long double *B)
{
  int i, j;

  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      {
	A[(((size_t)(i)) * (n) + (j))]= ((long double) i*(j+2) + 2) / n;
	B[(((size_t)(i)) * (n) + (j))]= ((long double) i*(j+3) + 3) / n;
      }
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int n, long double* A)

{
  int i, j;
  double sumsq = 0.0L;
  double sumabs = 0.0L;
  double count = 0.0L;
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      {
        double v = (long double)A[(((size_t)(i)) * (n) + (j))];
        sumsq += v * v;
        sumabs += fabsl(v);
        count += 1.0L;
      }
  printf("%.21Lg\n", sqrt(sumsq / count) / (sumabs / count + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_jacobi_2d(int tsteps,
		 int n,
		 long double *A,
		 long double *B)
{
  int t, i, j;
  for (t = 0; t < tsteps; t++)
    {
      for (i = 1; i < n - 1; i++)
	for (j = 1; j < n - 1; j++)
	  B[(((size_t)(i)) * (n) + (j))]= 0.18 * (A[(((size_t)(i)) * (n) + (j))]+ A[(((size_t)(i)) * (n) + (j-1))]+ A[(((size_t)(i)) * (n) + (1+j))]+ A[(((size_t)(1+i)) * (n) + (j))]+ A[(((size_t)(i-1)) * (n) + (j))]);
      for (i = 1; i < n - 1; i++)
	for (j = 1; j < n - 1; j++)
	  A[(((size_t)(i)) * (n) + (j))]= 0.18 * (B[(((size_t)(i)) * (n) + (j))]+ B[(((size_t)(i)) * (n) + (j-1))]+ B[(((size_t)(i)) * (n) + (1+j))]+ B[(((size_t)(1+i)) * (n) + (j))]+ B[(((size_t)(i-1)) * (n) + (j))]);
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int tsteps = TSTEPS;

  /* Variable declaration/allocation. */
  long double* A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double* B = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A, B);

  /* Run kernel. */
  kernel_jacobi_2d(tsteps, n, A, B);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, (long double*)(A));

  /* Be clean. */
  free((void*)A);
  free((void*)B);

  return 0;
}
