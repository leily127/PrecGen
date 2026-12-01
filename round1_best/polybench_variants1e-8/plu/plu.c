/**
 * PLU Decomposition (PA = LU)
 * Implemented according to the provided right-looking Algorithm 2.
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

/* 打印输出以防止编译器过度优化 (完全保持原版不变) */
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

/* 核心核函数：Algorithm 2 PLU 分解 */
static
void kernel_lu(int n,
		 long double *A)
{
  int i, j, k;
  
  /* 在内部初始化置换数组 P */
  int *P = (int*)malloc((size_t)(n) * sizeof(int));
  for (i = 0; i < n; i++) {
    P[i] = i;
  }

  /* 对应图中的主循环 for i <- 1 to n do (C 语言从 0 开始) */
  for (i = 0; i < n; i++) {
    
    /* 步骤 3: 找到第 i 列中绝对值最大的主元 k */
    int pivot = i;
    long double max_val = fabsl(A[(((size_t)(i)) * (n) + (i))]);
    for (k = i + 1; k < n; k++) {
      long double cur_val = fabsl(A[(((size_t)(k)) * (n) + (i))]);
      if (cur_val > max_val) {
        max_val = cur_val;
        pivot = k;
      }
    }

    /* 步骤 4-9: 交换 U, P 的 i 行与 k 行，以及 L 的同步处理 */
    if (pivot != i) {
      /* 交换置换数组记录 */
      int temp_p = P[i];
      P[i] = P[pivot];
      P[pivot] = temp_p;

      /* 原地交换整行：这一步精妙地等价于图中繁琐的 Ui,Uk 交换和 L 的共轭交换操作 */
      for (j = 0; j < n; j++) {
        long double temp = A[(((size_t)(i)) * (n) + (j))];
        A[(((size_t)(i)) * (n) + (j))] = A[(((size_t)(pivot)) * (n) + (j))];
        A[(((size_t)(pivot)) * (n) + (j))] = temp;
      }
    }

    /* 步骤 10-13: 计算乘子并更新右下方的剩余子矩阵 */
    for (j = i + 1; j < n; j++) {
      /* 计算 L_{ji} <- U_{ji} / U_{ii} */
      if (A[(((size_t)(i)) * (n) + (i))] != 0.0L) {
        A[(((size_t)(j)) * (n) + (i))] /= A[(((size_t)(i)) * (n) + (i))];
      }
      
      /* 执行行更新 U_j <- U_j - L_{ji} * U_i */
      for (k = i + 1; k < n; k++) {
        A[(((size_t)(j)) * (n) + (k))] -= A[(((size_t)(j)) * (n) + (i))] * A[(((size_t)(i)) * (n) + (k))];
      }
    }
  }

  /* 释放内部动态数组 */
  free(P);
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

  /* Prevent dead-code elimination. All live-out data must be printed
     by the function call in argument. */
  print_array(n, A);

  /* Be clean. */
  free((void*)A);

  return 0;
}