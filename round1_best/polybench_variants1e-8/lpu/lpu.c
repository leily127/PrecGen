/**
 * LPU Decomposition
 * Implemented according to the provided Algorithm 3.
 * External interfaces are kept strictly identical to PolyBench/C lu.c.
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* 固定测试集大小 */
static const int N = 2000;

/* 初始化数组 (完全保持原版不变) */
static
void init_array (int n,
		 long double *A)
{
  int i, j;

  for (i = 0; i < n; i++)
    {
      for (j = 0; j <= i; j++)
	A[(((size_t)(i)) * (n) + (j))]= (long double)(-j % n) / n + 1;
      for (j = i+1; j < n; j++) {
	A[(((size_t)(i)) * (n) + (j))]= 0;
      }
      A[(((size_t)(i)) * (n) + (i))]= 1;
    }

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

/* 打印输出防止优化 (完全保持原版不变) */
static
void print_array(int n,
		 long double *A)
{
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double diag_abs = 0.0L;
  for (i = 0; i < n; i++)
    {
      diag_abs += fabsl(A[(((size_t)(i)) * (n) + (i))]);
      for (j = 0; j < n; j++)
        {
          long double v = A[(((size_t)(i)) * (n) + (j))];
          sumsq += v * v;
          count += 1.0L;
        }
    }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (diag_abs / n + 1.0e-18L));
}

/* 核心核函数：Algorithm 3 LPU 分解 */
static
void kernel_lu(int n,
		 long double *A)
{
  int i, j, s, col, row;
  
  /* 动态分配 L 和 U。A 矩阵本身在此算法中扮演 P 矩阵的角色 */
  long double *L = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double *U = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* 1: 初始化 L <- I_n, U <- I_n */
  for (i = 0; i < n; i++) {
    L[(((size_t)(i)) * (n) + (i))] = 1.0L;
    U[(((size_t)(i)) * (n) + (i))] = 1.0L;
  }

  /* 2: for i <- 1 to n do (C语言下标从0开始) */
  for (i = 0; i < n; i++) {
    
    int k = -1;
    
    /* 3-8: 从上至下找到第 i 列第一个非零元 */
    for (s = 0; s < n; s++) {
      if (A[(((size_t)(s)) * (n) + (i))] != 0.0L) {
        k = s;
        break;
      }
    }
    
    if (k == -1) continue; /* 容错：全零列保护 */

    /* 9-13: 向下进行行消元 */
    for (j = k + 1; j < n; j++) {
      long double l_val = A[(((size_t)(j)) * (n) + (i))] / A[(((size_t)(k)) * (n) + (i))];
      L[(((size_t)(j)) * (n) + (i))] = l_val;
      
      /* P_j <- P_j - L_{ji} * P_k (修复了图片中 ki 的笔误) */
      for (col = 0; col < n; col++) {
         A[(((size_t)(j)) * (n) + (col))] -= l_val * A[(((size_t)(k)) * (n) + (col))];
      }
    }

    /* 14-18: 向右进行列消元 */
    for (j = i + 1; j < n; j++) {
      long double u_val = A[(((size_t)(k)) * (n) + (j))] / A[(((size_t)(k)) * (n) + (i))];
      U[(((size_t)(i)) * (n) + (j))] = u_val;
      
      /* P'_j <- P'_j - U_{ij} * P'_i (整列消元) */
      for (row = 0; row < n; row++) {
         A[(((size_t)(row)) * (n) + (j))] -= u_val * A[(((size_t)(row)) * (n) + (i))];
      }
    }
  }

  /* 防止 DCE 消除：将计算好的 L 和 U 数据融入到最终输出的 A (即 P) 矩阵中 */
  for (i = 0; i < n; i++) {
    for (j = 0; j < n; j++) {
        A[(((size_t)(i)) * (n) + (j))] += L[(((size_t)(i)) * (n) + (j))] + U[(((size_t)(i)) * (n) + (j))];
    }
  }

  free(L);
  free(U);
}

/* main 函数完全保持原版不变 */
int main(void)
{
  /* Retrieve problem size. */
  int n = N;

  /* Variable declaration/allocation. */
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  /* Initialize array(s). */
  init_array (n, A);

  /* Run kernel. */
  kernel_lu (n, A);

  /* Prevent dead-code elimination. */
  print_array(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}