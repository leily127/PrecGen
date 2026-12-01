/* Auto-generated variant from Mix-2mm: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* 2mm.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int NI = 800;
static const int NJ = 900;
static const int NK = 1100;
static const int NL = 1200;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */


static void init_array_1(int ni, int nj, int nk, int nl, float* alpha, float* beta, float* A, float* B, float* C, float* D)
{
  int i, j;

  *alpha = 1.5;
  *beta = 1.2;
  for (i = 0; i < ni; i++)
    for (j = 0; j < nk; j++)
      A[(((size_t)(i)) * (nk) + (j))]= (double) ((i*j+1) % ni) / ni;
  for (i = 0; i < nk; i++)
    for (j = 0; j < nj; j++)
      B[(((size_t)(i)) * (nj) + (j))]= (double) (i*(j+1) % nj) / nj;
  for (i = 0; i < nj; i++)
    for (j = 0; j < nl; j++)
      C[(((size_t)(i)) * (nl) + (j))]= (double) ((i*(j+3)+1) % nl) / nl;
  for (i = 0; i < ni; i++)
    for (j = 0; j < nl; j++)
      D[(((size_t)(i)) * (nl) + (j))]= (double) (i*(j+2) % nk) / nk;
}



/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */


static void print_array_1(int ni, int nl, float* D)

{
  int i, j;
  long double sumsq = 0.0L;
  long double sumabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < ni; i++)
    for (j = 0; j < nl; j++)
      {
        long double v = (long double)D[(((size_t)(i)) * (nl) + (j))];
        sumsq += v * v;
        sumabs += fabsl(v);
        count += 1.0L;
      }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (sumabs / count + 1.0e-18L));
}



/* Main computational kernel. The whole function will be timed,
   including the call and return. */


static void kernel_2mm_1(int ni, int nj, int nk, int nl, float alpha, float beta, float* tmp, float* A, float* B, float* C, float* D)
{
  int i, j, k;
  /* D := alpha*A*B*C + beta*D */
  for (i = 0; i < ni; i++)
    for (j = 0; j < nj; j++)
      {
	tmp[(((size_t)(i)) * (nj) + (j))]= 0.0;
	for (k = 0; k < nk; ++k)
	  tmp[(((size_t)(i)) * (nj) + (j))]+= alpha * A[(((size_t)(i)) * (nk) + (k))]* B[(((size_t)(k)) * (nj) + (j))];
      }
  for (i = 0; i < ni; i++)
    for (j = 0; j < nl; j++)
      {
	D[(((size_t)(i)) * (nl) + (j))]*= beta;
	for (k = 0; k < nj; ++k)
	  D[(((size_t)(i)) * (nl) + (j))]+= tmp[(((size_t)(i)) * (nj) + (k))]* C[(((size_t)(k)) * (nl) + (j))];
      }
}



int main(void)
{
  /* Retrieve problem size. */
  int ni = NI;
  int nj = NJ;
  int nk = NK;
  int nl = NL;

  /* Variable declaration/allocation. */
  float alpha;
  float beta;
  float* tmp = (float*)calloc((size_t)(ni) * (nj), sizeof(float));
  float* A = (float*)calloc((size_t)(ni) * (nk), sizeof(float));
  float* B = (float*)calloc((size_t)(nk) * (nj), sizeof(float));
  float* C = (float*)calloc((size_t)(nj) * (nl), sizeof(float));
  float* D = (float*)calloc((size_t)(ni) * (nl), sizeof(float));

  /* Initialize array(s). */
  init_array_1 (ni, nj, nk, nl, &alpha, &beta,
	      A,
	      B,
	      C,
	      D);

  /* Run kernel. */
  kernel_2mm_1 (ni, nj, nk, nl,
	      alpha, beta,
	      tmp,
	      A,
	      B,
	      C,
	      D);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array_1(ni, nl,  D);

  /* Be clean. */
  free((void*)tmp);
  free((void*)A);
  free((void*)B);
  free((void*)C);
  free((void*)D);

  return 0;
}
