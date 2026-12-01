/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* correlation.c: this file is part of PolyBench/C */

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

  *float_n = (long double)N;

  for (i = 0; i < N; i++)
    for (j = 0; j < M; j++)
      data[(((size_t)(i)) * (m) + (j))]= (long double)(i*j)/M + i;

}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int m,
		 long double *corr)

{
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < m; i++)
    for (j = 0; j < m; j++)
      {
        long double v = corr[(((size_t)(i)) * (m) + (j))];
        sumsq += v * v;
        count += 1.0L;
      }
  printf("%.21Lg\n", sqrtl(sumsq / count));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_correlation(int m,
		 int n,
		 long double float_n,
		 long double *data,
		 long double *corr,
		 long double *mean,
		 long double *stddev)
{
  int i, j, k;

  long double eps = 0.1L;
  for (j = 0; j < m; j++)
    {
      mean[j] = 0.0;
      for (i = 0; i < n; i++)
	mean[j] += data[(((size_t)(i)) * (m) + (j))];
      mean[j] /= float_n;
    }

   for (j = 0; j < m; j++)
    {
      stddev[j] = 0.0;
      for (i = 0; i < n; i++)
        stddev[j] += (data[(((size_t)(i)) * (m) + (j))]- mean[j]) * (data[(((size_t)(i)) * (m) + (j))]- mean[j]);
      stddev[j] /= float_n;
      stddev[j] = sqrtl(stddev[j]);
      /* The following in an inelegant but usual way to handle
         near-zero std. dev. values, which below would cause a zero-
         divide. */
      stddev[j] = stddev[j] <= eps ? 1.0 : stddev[j];
    }

  /* Center and reduce the column vectors. */
  for (i = 0; i < n; i++)
    for (j = 0; j < m; j++)
      {
        data[(((size_t)(i)) * (m) + (j))]-= mean[j];
        data[(((size_t)(i)) * (m) + (j))]/= sqrtl(float_n) * stddev[j];
      }

  /* Calculate the m * m correlation matrix. */
  for (i = 0; i < m-1; i++)
    {
      corr[(((size_t)(i)) * (m) + (i))]= 1.0;
      for (j = i+1; j < m; j++)
        {
          corr[(((size_t)(i)) * (m) + (j))]= 0.0;
          for (k = 0; k < n; k++)
            corr[(((size_t)(i)) * (m) + (j))]+= (data[(((size_t)(k)) * (m) + (i))]* data[(((size_t)(k)) * (m) + (j))]);
          corr[(((size_t)(j)) * (m) + (i))]= corr[(((size_t)(i)) * (m) + (j))];
        }
    }
  corr[(((size_t)(m-1)) * (m) + (m-1))]= 1.0;
}

int main(void)
{
  /* Retrieve problem size. */
  int n = N;
  int m = M;

  /* Variable declaration/allocation. */
  long double float_n;
  long double *data = (long double*)calloc((size_t)(n) * (m), sizeof(long double));
  long double *corr = (long double*)calloc((size_t)(m) * (m), sizeof(long double));
  long double *mean = (long double*)calloc((size_t)(m), sizeof(long double));
  long double *stddev = (long double*)calloc((size_t)(m), sizeof(long double));

  /* Initialize array(s). */
  init_array (m, n, &float_n, data);

  /* Run kernel. */
  kernel_correlation (m, n, float_n,
		      data,
		      corr,
		      mean,
		      stddev);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(m, corr);

  /* Be clean. */
  free((void*)data);
  free((void*)corr);
  free((void*)mean);
  free((void*)stddev);

  return 0;
}
