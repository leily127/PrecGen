/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* covariance.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int M = 1200;
static const int N = 1400;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int m,
		 int n,
		 long double *float_n,
		 long double *data)
{
  int i, j;

  *float_n = (long double)n;

  for (i = 0; i < N; i++)
    for (j = 0; j < M; j++)
      data[(((size_t)(i)) * (m) + (j))]= ((long double) i*j) / M;
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int m,
		 long double *cov)

{
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double diag_abs = 0.0L;
  for (i = 0; i < m; i++)
    {
      diag_abs += fabsl(cov[(((size_t)(i)) * (m) + (i))]);
      for (j = 0; j < m; j++)
        {
          long double v = cov[(((size_t)(i)) * (m) + (j))];
          sumsq += v * v;
          count += 1.0L;
        }
    }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (diag_abs / m + 1.0e-18L));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_covariance(int m,
		 int n,
		 long double float_n,
		 long double *data,
		 long double *cov,
		 long double *mean)
{
  int i, j, k;
  for (j = 0; j < m; j++)
    {
      mean[j] = 0.0;
      for (i = 0; i < n; i++)
        mean[j] += data[(((size_t)(i)) * (m) + (j))];
      mean[j] /= float_n;
    }

  for (i = 0; i < n; i++)
    for (j = 0; j < m; j++)
      data[(((size_t)(i)) * (m) + (j))]-= mean[j];

  for (i = 0; i < m; i++)
    for (j = i; j < m; j++)
      {
        cov[(((size_t)(i)) * (m) + (j))]= 0.0;
        for (k = 0; k < n; k++)
	  cov[(((size_t)(i)) * (m) + (j))]+= data[(((size_t)(k)) * (m) + (i))]* data[(((size_t)(k)) * (m) + (j))];
        cov[(((size_t)(i)) * (m) + (j))]/= (float_n - 1.0);
        cov[(((size_t)(j)) * (m) + (i))]= cov[(((size_t)(i)) * (m) + (j))];
      }
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int m = M;

  /* Variable declaration/allocation. */
  long double float_n;
  long double *data = (long double*)calloc((size_t)(n) * (m), sizeof(long double));
  long double *cov = (long double*)calloc((size_t)(m) * (m), sizeof(long double));
  long double *mean = (long double*)calloc((size_t)(m), sizeof(long double));

  /* Initialize array(s). */
  init_array (m, n, &float_n, data);

  /* Run kernel. */
  kernel_covariance (m, n, float_n,
		     data,
		     cov,
		     mean);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(m, cov);

  /* Be clean. */
  free((void*)data);
  free((void*)cov);
  free((void*)mean);

  return 0;
}
