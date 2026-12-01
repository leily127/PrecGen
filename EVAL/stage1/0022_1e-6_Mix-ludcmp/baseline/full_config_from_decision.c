/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* ludcmp.c: this file is part of PolyBench/C */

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
void init_array (int n,
		 long double *A,
		 long double *b,
		 long double *x,
		 long double *y)
{
  int i, j;
  long double fn = (long double)n;

  for (i = 0; i < n; i++)
    {
      x[i] = 0;
      y[i] = 0;
      b[i] = (i+1)/fn/2.0 + 4;
    }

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
  /* not necessary for LU, but using same code as cholesky */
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
void kernel_ludcmp(int n,
		 long double *A,
		 long double *b,
		 long double *x,
		 long double *y)
{
  int i, j, k;

  long double w;
  for (i = 0; i < n; i++) {
    for (j = 0; j <i; j++) {
       w = A[(((size_t)(i)) * (n) + (j))];
       for (k = 0; k < j; k++) {
          w -= A[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(k)) * (n) + (j))];
       }
        A[(((size_t)(i)) * (n) + (j))]= w / A[(((size_t)(j)) * (n) + (j))];
    }
   for (j = i; j < n; j++) {
       w = A[(((size_t)(i)) * (n) + (j))];
       for (k = 0; k < i; k++) {
          w -= A[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(k)) * (n) + (j))];
       }
       A[(((size_t)(i)) * (n) + (j))]= w;
    }
  }

  for (i = 0; i < n; i++) {
     w = b[i];
     for (j = 0; j < i; j++)
        w -= A[(((size_t)(i)) * (n) + (j))]* y[j];
     y[i] = w;
  }

   for (i = n-1; i >=0; i--) {
     w = y[i];
     for (j = i+1; j < n; j++)
        w -= A[(((size_t)(i)) * (n) + (j))]* x[j];
     x[i] = w / A[(((size_t)(i)) * (n) + (i))];
  }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  long double* A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double* b = (long double*)calloc((size_t)(n), sizeof(long double));
  long double* x = (long double*)calloc((size_t)(n), sizeof(long double));
  long double* y = (long double*)calloc((size_t)(n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n,
	      A,
	      b,
	      x,
	      y);

  /* Run kernel. */
  kernel_ludcmp (n,
		 A,
		 b,
		 x,
		 y);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, x);

  /* Be clean. */
  free((void*)A);
  free((void*)b);
  free((void*)x);
  free((void*)y);

  return 0;
}
