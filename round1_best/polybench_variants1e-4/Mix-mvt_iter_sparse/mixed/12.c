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


static void init_array_1(int n, float* x1, float* x2, float* y_1, float* y_2, float* A)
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


static void print_array_1(int n, float* x1, float* x2)

{
  int i;
  double sumsq = 0.0L;
  long double maxabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++) {
    long double v1 = (long double)x1[i];
    double v2 = (long double)x2[i];
    sumsq += v1 * v1 + v2 * v2;
    if (fabsl(v1) > maxabs)
      maxabs = fabsl(v1);
    if (fabsl(v2) > maxabs)
      maxabs = fabsl(v2);
    count += 2.0L;
  }
  printf("%.21Lg\n", sqrt(sumsq / count) / (maxabs + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */


static void kernel_mvt_1(int n, float* x1, float* x2, float* y_1, float* y_2, float* A)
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
  float* A = (float*)calloc((size_t)(n) * (n), sizeof(float));
  float* x1 = (float*)calloc((size_t)(n), sizeof(float));
  float* x2 = (float*)calloc((size_t)(n), sizeof(float));
  float* y_1 = (float*)calloc((size_t)(n), sizeof(float));
  float* y_2 = (float*)calloc((size_t)(n), sizeof(float));

  /* Initialize array(s). */
  init_array_1 (n,
	      x1,
	      x2,
	      y_1,
	      y_2,
	      A);

  /* Run kernel. */
  kernel_mvt_1 (n,
	      x1,
	      x2,
	      y_1,
	      y_2,
	      A);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(n, x1, x2);

  /* Be clean. */
  free((void*)A);
  free((void*)x1);
  free((void*)x2);
  free((void*)y_1);
  free((void*)y_2);

  return 0;
}
