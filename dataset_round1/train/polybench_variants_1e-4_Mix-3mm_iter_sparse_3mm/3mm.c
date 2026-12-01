/* Auto-generated variant from Mix-3mm: iter_sparse */
/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* 3mm.c: this file is part of PolyBench/C */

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
static const int NK = 1000;
static const int NL = 1100;
static const int NM = 1200;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array(int ni,
		 int nj,
		 int nk,
		 int nl,
		 int nm,
		 double *A,
		 double *B,
		 double *C,
		 double *D)
{
  int i, j;

  for (i = 0; i < ni; i++)
    for (j = 0; j < nk; j++)
      A[(((size_t)(i)) * (nk) + (j))]= (double) ((i*j+1) % ni) / (5*ni);
  for (i = 0; i < nk; i++)
    for (j = 0; j < nj; j++)
      B[(((size_t)(i)) * (nj) + (j))]= (double) ((i*(j+1)+2) % nj) / (5*nj);
  for (i = 0; i < nj; i++)
    for (j = 0; j < nm; j++)
      C[(((size_t)(i)) * (nm) + (j))]= (double) (i*(j+3) % nl) / (5*nl);
  for (i = 0; i < nm; i++)
    for (j = 0; j < nl; j++)
      D[(((size_t)(i)) * (nl) + (j))]= (double) ((i*(j+2)+2) % nk) / (5*nk);
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int ni,
		 int nl,
		 double *G)

{
  int i, j;
  long double sumsq = 0.0L;
  long double sumabs = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < ni; i++)
    for (j = 0; j < nl; j++)
      {
        long double v = (long double)G[(((size_t)(i)) * (nl) + (j))];
        sumsq += v * v;
        sumabs += fabsl(v);
        count += 1.0L;
      }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (sumabs / count + 1.0e-18L));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static
void kernel_3mm(int ni,
		 int nj,
		 int nk,
		 int nl,
		 int nm,
		 double *E,
		 double *A,
		 double *B,
		 double *F,
		 double *C,
		 double *D,
		 double *G)
{
  int i, j, k;
  /* E := A*B */
  for (i = 0; i < ni; i++)
    for (j = 0; j < nj; j++)
      {
	E[(((size_t)(i)) * (nj) + (j))]= 0.0;
	for (k = 0; k < nk; ++k)
	  E[(((size_t)(i)) * (nj) + (j))]+= A[(((size_t)(i)) * (nk) + (k))]* B[(((size_t)(k)) * (nj) + (j))];
      }
  /* F := C*D */
  for (i = 0; i < nj; i++)
    for (j = 0; j < nl; j++)
      {
	F[(((size_t)(i)) * (nl) + (j))]= 0.0;
	for (k = 0; k < nm; ++k)
	  F[(((size_t)(i)) * (nl) + (j))]+= C[(((size_t)(i)) * (nm) + (k))]* D[(((size_t)(k)) * (nl) + (j))];
      }
  /* G := E*F */
  for (i = 0; i < ni; i++)
    for (j = 0; j < nl; j++)
      {
	G[(((size_t)(i)) * (nl) + (j))]= 0.0;
	for (k = 0; k < nj; ++k)
	  G[(((size_t)(i)) * (nl) + (j))]+= E[(((size_t)(i)) * (nj) + (k))]* F[(((size_t)(k)) * (nl) + (j))];
      }
}

int main(void)
{
  /* Retrieve problem size. */
  int ni = NI;
  int nj = NJ;
  int nk = NK;
  int nl = NL;
  int nm = NM;

  /* Variable declaration/allocation. */
  double *E = (double*)calloc((size_t)(ni) * (nj), sizeof(double));
  double *A = (double*)calloc((size_t)(ni) * (nk), sizeof(double));
  double *B = (double*)calloc((size_t)(nk) * (nj), sizeof(double));
  double *F = (double*)calloc((size_t)(nj) * (nl), sizeof(double));
  double *C = (double*)calloc((size_t)(nj) * (nm), sizeof(double));
  double *D = (double*)calloc((size_t)(nm) * (nl), sizeof(double));
  double *G = (double*)calloc((size_t)(ni) * (nl), sizeof(double));

  /* Initialize array(s). */
  init_array (ni, nj, nk, nl, nm,
	      A,
	      B,
	      C,
	      D);

  /* Run kernel. */
  kernel_3mm (ni, nj, nk, nl, nm,
	      E,
	      A,
	      B,
	      F,
	      C,
	      D,
	      G);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(ni, nl,  G);

  /* Be clean. */
  free((void*)E);
  free((void*)A);
  free((void*)B);
  free((void*)F);
  free((void*)C);
  free((void*)D);
  free((void*)G);

  return 0;
}
