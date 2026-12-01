/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* gramschmidt.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int M = 1000;
static const int N = 1200;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */


static void init_array_1(int m, int n, double* A, double* R, double* Q)
{
  int i, j;

  for (i = 0; i < m; i++)
    for (j = 0; j < n; j++) {
      A[(((size_t)(i)) * (n) + (j))]= (((long double) ((i*j) % m) / m )*100) + 10;
      Q[(((size_t)(i)) * (n) + (j))]= 0.0;
    }
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      R[(((size_t)(i)) * (n) + (j))]= 0.0;
}



/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int m, int n, double* A, double* R, double* Q)

{
  int i, j;
  double sumsq_a = 0.0L; double sumabs_a = 0.0L; double count_a = 0.0L;
  double sumsq_q = 0.0L; double sumabs_q = 0.0L; double count_q = 0.0L;
  long double sumsq_r = 0.0L; double sumabs_r = 0.0L; double count_r = 0.0L;
  for (i = 0; i < m; i++)
    for (j = 0; j < n; j++) {
      float a = A[(((size_t)(i)) * (n) + (j))];
      float q = Q[(((size_t)(i)) * (n) + (j))];
      sumsq_a += a * a;
      sumabs_a += fabsl(a);
      count_a += 1.0L;
      sumsq_q += q * q;
      sumabs_q += fabsl(q);
      count_q += 1.0L;
    }
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++)
      {
        float r = R[(((size_t)(i)) * (n) + (j))];
        sumsq_r += r * r;
        sumabs_r += fabsl(r);
        count_r += 1.0L;
      }
  printf("%.21Lg\n",
         (sqrt(sumsq_a / count_a) / (sumabs_a / count_a + 1.0e-18L) +
          sqrt(sumsq_q / count_q) / (sumabs_q / count_q + 1.0e-18L) +
          sqrt(sumsq_r / count_r) / (sumabs_r / count_r + 1.0e-18L)) / 3.0L);
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */
/* QR Decomposition with Modified Gram Schmidt:
 http://www.inf.ethz.ch/personal/gander/ */


static void kernel_gramschmidt_1(int m, int n, double* A, double* R, double * Q)
{
  int i, j, k;

  long double nrm;
  for (k = 0; k < n; k++)
    {
      nrm = 0.0;
      for (i = 0; i < m; i++)
        nrm += A[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(i)) * (n) + (k))];
      R[(((size_t)(k)) * (n) + (k))]= sqrtl(nrm);
      for (i = 0; i < m; i++)
        Q[(((size_t)(i)) * (n) + (k))]= A[(((size_t)(i)) * (n) + (k))]/ R[(((size_t)(k)) * (n) + (k))];
      for (j = k + 1; j < n; j++)
	{
	  R[(((size_t)(k)) * (n) + (j))]= 0.0;
	  for (i = 0; i < m; i++)
	    R[(((size_t)(k)) * (n) + (j))]+= Q[(((size_t)(i)) * (n) + (k))]* A[(((size_t)(i)) * (n) + (j))];
	  for (i = 0; i < m; i++)
	    A[(((size_t)(i)) * (n) + (j))]= A[(((size_t)(i)) * (n) + (j))]- Q[(((size_t)(i)) * (n) + (k))]* R[(((size_t)(k)) * (n) + (j))];
	}
    }
}



int main(void)
{
  /* Retrieve problem size. */
  int m = M;
  int n = N;

  /* Variable declaration/allocation. */
  double* A = (double*)calloc((size_t)(m) * (n), sizeof(double));
  double* R = (double*)calloc((size_t)(n) * (n), sizeof(double));
  double* Q = (double*)calloc((size_t)(m) * (n), sizeof(double));

  /* Initialize array(s). */
  init_array_1 (m, n,
	      A,
	      R,
	      Q);

  /* Run kernel. */
  kernel_gramschmidt_1 (m, n,
		      A,
		      R,
		      Q);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(m, n, A, R, Q);

  /* Be clean. */
  free((void*)A);
  free((void*)R);
  free((void*)Q);

  return 0;
}
