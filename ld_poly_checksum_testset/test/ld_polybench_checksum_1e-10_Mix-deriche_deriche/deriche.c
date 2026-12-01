/**
 * This version is stamped on May 10, 2016
 *
 * Contact:
 *   Louis-Noel Pouchet <pouchet.ohio-state.edu>
 *   Tomofumi Yuki <tomofumi.yuki.fr>
 *
 * Web address: http://polybench.sourceforge.net
 */
/* deriche.c: this file is part of PolyBench/C */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Include polybench common header. */
/* Include benchmark-specific header. */
/* Fixed dataset sizes (LARGE_DATASET). */
static const int W = 4096;
static const int H = 2160;
/* Begin inlined benchmark parameters */
/* End inlined benchmark parameters */

/* Array initialization. */
static
void init_array (int w,
		 int h,
		 long double* alpha,
		 long double *imgIn,
		 long double *imgOut)
{
  int i, j;

  *alpha=0.25; //parameter of the filter

  //input should be between 0 and 1 (grayscale image pixel)
  for (i = 0; i < w; i++)
     for (j = 0; j < h; j++)
	imgIn[(((size_t)(i)) * (h) + (j))]= (long double) ((313*i+991*j)%65536) / 65535.0L;
}

/* DCE code. Must scan the entire live-out data.
   Can be used also to check the correctness of the output. */
static
void print_array(int w,
		 int h,
		 long double *imgOut)

{
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  for (i = 0; i < w; i++)
    for (j = 0; j < h; j++)
      {
        long double v = imgOut[(((size_t)(i)) * (h) + (j))];
        sumsq += v * v;
        count += 1.0L;
      }
  printf("%.21Lg\n", sqrtl(sumsq / count));
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
/* Original code provided by Gael Deest */
static
void kernel_deriche(int w,
		 int h,
		 long double alpha,
		 long double *imgIn,
		 long double *imgOut,
		 long double *y1,
		 long double *y2) {
    int i,j;
    long double xm1, tm1, ym1, ym2;
    long double xp1, xp2;
    long double tp1, tp2;
    long double yp1, yp2;

    long double k;
    long double a1, a2, a3, a4, a5, a6, a7, a8;
    long double b1, b2, c1, c2;
   k = (1.0-expl(-alpha))*(1.0-expl(-alpha))/(1.0+2.0*alpha*expl(-alpha)-expl(2.0*alpha));
   a1 = a5 = k;
   a2 = a6 = k*expl(-alpha)*(alpha-1.0);
   a3 = a7 = k*expl(-alpha)*(alpha+1.0);
   a4 = a8 = -k*expl(-2.0*alpha);
   b1 =  powl(2.0, -alpha);
   b2 = -expl(-2.0*alpha);
   c1 = c2 = 1;

   for (i=0; i<w; i++) {
        ym1 = 0.0;
        ym2 = 0.0;
        xm1 = 0.0;
        for (j=0; j<h; j++) {
            y1[(((size_t)(i)) * (h) + (j))]= a1*imgIn[(((size_t)(i)) * (h) + (j))]+ a2*xm1 + b1*ym1 + b2*ym2;
            xm1 = imgIn[(((size_t)(i)) * (h) + (j))];
            ym2 = ym1;
            ym1 = y1[(((size_t)(i)) * (h) + (j))];
        }
    }

    for (i=0; i<w; i++) {
        yp1 = 0.0;
        yp2 = 0.0;
        xp1 = 0.0;
        xp2 = 0.0;
        for (j=h-1; j>=0; j--) {
            y2[(((size_t)(i)) * (h) + (j))]= a3*xp1 + a4*xp2 + b1*yp1 + b2*yp2;
            xp2 = xp1;
            xp1 = imgIn[(((size_t)(i)) * (h) + (j))];
            yp2 = yp1;
            yp1 = y2[(((size_t)(i)) * (h) + (j))];
        }
    }

    for (i=0; i<w; i++)
        for (j=0; j<h; j++) {
            imgOut[(((size_t)(i)) * (h) + (j))]= c1 * (y1[(((size_t)(i)) * (h) + (j))]+ y2[(((size_t)(i)) * (h) + (j))]);
        }

    for (j=0; j<h; j++) {
        tm1 = 0.0;
        ym1 = 0.0;
        ym2 = 0.0;
        for (i=0; i<w; i++) {
            y1[(((size_t)(i)) * (h) + (j))]= a5*imgOut[(((size_t)(i)) * (h) + (j))]+ a6*tm1 + b1*ym1 + b2*ym2;
            tm1 = imgOut[(((size_t)(i)) * (h) + (j))];
            ym2 = ym1;
            ym1 = y1[(((size_t)(i)) * (h) + (j))];
        }
    }

    for (j=0; j<h; j++) {
        tp1 = 0.0;
        tp2 = 0.0;
        yp1 = 0.0;
        yp2 = 0.0;
        for (i=w-1; i>=0; i--) {
            y2[(((size_t)(i)) * (h) + (j))]= a7*tp1 + a8*tp2 + b1*yp1 + b2*yp2;
            tp2 = tp1;
            tp1 = imgOut[(((size_t)(i)) * (h) + (j))];
            yp2 = yp1;
            yp1 = y2[(((size_t)(i)) * (h) + (j))];
        }
    }

    for (i=0; i<w; i++)
        for (j=0; j<h; j++)
            imgOut[(((size_t)(i)) * (h) + (j))]= c2*(y1[(((size_t)(i)) * (h) + (j))]+ y2[(((size_t)(i)) * (h) + (j))]);
}

int main(void)
{
  /* Retrieve problem size. */
  int w = W;
  int h = H;

  /* Variable declaration/allocation. */
  long double alpha;
  long double *imgIn = (long double*)calloc((size_t)(w) * (h), sizeof(long double));
  long double *imgOut = (long double*)calloc((size_t)(w) * (h), sizeof(long double));
  long double *y1 = (long double*)calloc((size_t)(w) * (h), sizeof(long double));
  long double *y2 = (long double*)calloc((size_t)(w) * (h), sizeof(long double));

  /* Initialize array(s). */
  init_array (w, h, &alpha, imgIn, imgOut);

  /* Run kernel. */
  kernel_deriche (w, h, alpha, imgIn, imgOut, y1, y2);

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(w, h, imgOut);

  /* Be clean. */
  free((void*)imgIn);
  free((void*)imgOut);
  free((void*)y1);
  free((void*)y2);

  return 0;
}
