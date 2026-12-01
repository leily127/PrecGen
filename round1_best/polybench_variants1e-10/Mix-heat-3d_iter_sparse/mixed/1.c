/* Auto-generated variant from Mix-heat-3d: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* heat-3d.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int TSTEPS = 500;
static const int N = 120;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int n,
		 long double *A,
		 long double *B)
{
  int i, j, k;

  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      for (k = 0; k < n; k++)
        A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]= B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]= (long double) (i + j + (n-k))* 10 / (n);
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int n, long double* A)

{
  int i, j, k;
  long double sumsq = 0.0L;
  long double sumabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      for (k = 0; k < n; k++)
        {
          long double v = (long double)A[(((size_t)(i)) * (n) * (n) + ((size_t)(j)) * (n) + (k))];
          sumsq += v * v;
          sumabs += fabsl(v);
          count += 1.0L;
        }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (sumabs / count + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_heat_3d(int tsteps,
		 int n,
		 long double *A,
		 long double *B)
{
  int t, i, j, k;
    for (t = 1; t <= TSTEPS; t++) {
        for (i = 1; i < n-1; i++) {
            for (j = 1; j < n-1; j++) {
                for (k = 1; k < n-1; k++) {
                    B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]=   0.125 * (A[(((((size_t)(i+1)) * (n) + (j))) * (n) + (k))]- 2.0 * A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ A[(((((size_t)(i-1)) * (n) + (j))) * (n) + (k))])
                                 + 0.125 * (A[(((((size_t)(i)) * (n) + (j+1))) * (n) + (k))]- 2.0 * A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ A[(((((size_t)(i)) * (n) + (j-1))) * (n) + (k))])
                                 + 0.125 * (A[(((((size_t)(i)) * (n) + (j))) * (n) + (k+1))]- 2.0 * A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ A[(((((size_t)(i)) * (n) + (j))) * (n) + (k-1))])
                                 + A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))];
                }
            }
        }
        for (i = 1; i < n-1; i++) {
           for (j = 1; j < n-1; j++) {
               for (k = 1; k < n-1; k++) {
                   A[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]=   0.125 * (B[(((((size_t)(i+1)) * (n) + (j))) * (n) + (k))]- 2.0 * B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ B[(((((size_t)(i-1)) * (n) + (j))) * (n) + (k))])
                                + 0.125 * (B[(((((size_t)(i)) * (n) + (j+1))) * (n) + (k))]- 2.0 * B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ B[(((((size_t)(i)) * (n) + (j-1))) * (n) + (k))])
                                + 0.125 * (B[(((((size_t)(i)) * (n) + (j))) * (n) + (k+1))]- 2.0 * B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))]+ B[(((((size_t)(i)) * (n) + (j))) * (n) + (k-1))])
                                + B[(((((size_t)(i)) * (n) + (j))) * (n) + (k))];
               }
           }
       }
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int tsteps = TSTEPS;

  /* Variable declaration/allocation. */
  long double* A = (long double*)calloc((size_t)(n) * (n) * (n), sizeof(long double));
  long double* B = (long double*)calloc((size_t)(n) * (n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A, B);

  /* Run kernel. */
  kernel_heat_3d (tsteps, n, A, B);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, (long double*)(A));

  /* Be clean. */
  free((void*)A);

  return 0;
}
