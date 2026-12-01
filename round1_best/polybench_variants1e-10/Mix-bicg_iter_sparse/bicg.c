/* Auto-generated variant from Mix-bicg: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* bicg.c: this file is part of PolyBench/C */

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
		 double *r,
		 double *p)
{
  int i, j;

  for (i = 0; i < m; i++)
    p[i] = (double)(i % m) / m;
  for (i = 0; i < n; i++) {
    r[i] = (double)(i % n) / n;
    for (j = 0; j < m; j++)
      A[(((size_t)(i)) * (m) + (j))]= (double) (i*(j+1) % n)/n;
  }
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int m,
		 int n,
		 double *s,
		 double *q)

{
  int i;
  long double sumsq = 0.0L;
  long double maxabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < n; i++)
    {
      long double v = (long double)s[i];
      sumsq += v * v;
      if (fabsl(v) > maxabs)
        maxabs = fabsl(v);
      count += 1.0L;
    }
  for (i = 0; i < m; i++)
    {
      long double v = (long double)q[i];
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
void kernel_bicg(int m,
		 int n,
		 double *A,
		 double *s,
		 double *q,
		 double *p,
		 double *r)
{
  int i, j;
  for (i = 0; i < m; i++)
    s[i] = 0;
  for (i = 0; i < n; i++)
    {
      q[i] = 0.0;
      for (j = 0; j < m; j++)
	{
	  s[j] = s[j] + r[i] * A[(((size_t)(i)) * (m) + (j))];
	  q[i] = q[i] + A[(((size_t)(i)) * (m) + (j))]* p[j];
	}
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int m = M;

  /* Variable declaration/allocation. */
  double *A = (double*)calloc((size_t)(n) * (m), sizeof(double));
  double *s = (double*)calloc((size_t)(m), sizeof(double));
  double *q = (double*)calloc((size_t)(n), sizeof(double));
  double *p = (double*)calloc((size_t)(m), sizeof(double));
  double *r = (double*)calloc((size_t)(n), sizeof(double));

  /* Initialize array(s). */
  init_array (m, n,
	      A,
	      r,
	      p);

  /* Run kernel. */
  kernel_bicg (m, n,
	       A,
	       s,
	       q,
	       p,
	       r);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(m, n, s, q);

  /* Be clean. */
  free((void*)A);
  free((void*)s);
  free((void*)q);
  free((void*)p);
  free((void*)r);

  return 0;
}
