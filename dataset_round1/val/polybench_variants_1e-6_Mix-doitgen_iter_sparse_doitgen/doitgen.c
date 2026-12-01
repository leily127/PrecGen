/* Auto-generated variant from Mix-doitgen: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* doitgen.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int NQ = 140;
static const int NR = 150;
static const int NP = 160;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array(int nr,
		 int nq,
		 int np,
		 double *A,
		 double *C4)
{
  int i, j, k;

  for (i = 0; i < nr; i++)
    for (j = 0; j < nq; j++)
      for (k = 0; k < np; k++)
	A[(((((size_t)(i)) * (nq) + (j))) * (np) + (k))]= (double) ((i*j + k)%np) / np;
  for (i = 0; i < np; i++)
    for (j = 0; j < np; j++)
      C4[(((size_t)(i)) * (np) + (j))]= (double) (i*j % np) / np;
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int nr,
		 int nq,
		 int np,
		 double *A)

{
  int i, j, k;
  long double sumsq = 0.0L;
  long double sumabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < nr; i++)
    for (j = 0; j < nq; j++)
      for (k = 0; k < np; k++)
        {
          long double v = (long double)A[(((size_t)(i)) * (nq) * (np) + ((size_t)(j)) * (np) + (k))];
          sumsq += v * v;
          sumabs += fabsl(v);
          count += 1.0L;
        }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (sumabs / count + 1.0e-18L));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
void kernel_doitgen(int nr,
		 int nq,
		 int np,
		 double *A,
		 double *C4,
		 double *sum)
{
  int r, q, p, s;
  for (r = 0; r < nr; r++)
    for (q = 0; q < nq; q++)  {
      for (p = 0; p < np; p++)  {
	sum[p] = 0.0;
	for (s = 0; s < np; s++)
	  sum[p] += A[(((((size_t)(r)) * (nq) + (q))) * (np) + (s))]* C4[(((size_t)(s)) * (np) + (p))];
      }
      for (p = 0; p < np; p++)
	A[(((((size_t)(r)) * (nq) + (q))) * (np) + (p))]= sum[p];
    }
}

int main(void)
{
  /* Retrieve problem size. */
  int nr = NR;
  int nq = NQ;
  int np = NP;

  /* Variable declaration/allocation. */
  double *A = (double*)calloc((size_t)(nr) * (nq) * (np), sizeof(double));
  double *sum = (double*)calloc((size_t)(np), sizeof(double));
  double *C4 = (double*)calloc((size_t)(np) * (np), sizeof(double));

  /* Initialize array(s). */
  init_array (nr, nq, np,
	      A,
	      C4);

  /* Run kernel. */
  kernel_doitgen (nr, nq, np,
		  A,
		  C4,
		  sum);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(nr, nq, np,  A);

  /* Be clean. */
  free((void*)A);
  free((void*)sum);
  free((void*)C4);

  return 0;
}
