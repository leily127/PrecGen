/**
 * Eigenvalue Decomposition (EVD) using Cyclic Jacobi Method
 * Targets Diagonalizable Square Matrices (Symmetric Matrices)
 * Compatible with PolyBench/C lu.c structure
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int N = 2000;

/* Array initialization. 
   保留原始生成对称正定矩阵的逻辑，实对称矩阵必然可对角化 */
static void init_array (int n, long double *A) {
  int i, j;
  for (i = 0; i < n; i++) {
    for (j = 0; j <= i; j++) A[(((size_t)(i)) * (n) + (j))]= (long double)(-j % n) / n + 1;
    for (j = i+1; j < n; j++) A[(((size_t)(i)) * (n) + (j))]= 0;
    A[(((size_t)(i)) * (n) + (i))]= 1;
  }

  int r,s,t;
  long double *B = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  for (r = 0; r < n; ++r) for (s = 0; s < n; ++s) B[(((size_t)(r)) * (n) + (s))]= 0;
  for (t = 0; t < n; ++t) for (r = 0; r < n; ++r) for (s = 0; s < n; ++s)
    B[(((size_t)(r)) * (n) + (s))]+= A[(((size_t)(r)) * (n) + (t))]* A[(((size_t)(s)) * (n) + (t))];
  for (r = 0; r < n; ++r) for (s = 0; s < n; ++s)
    A[(((size_t)(r)) * (n) + (s))]= B[(((size_t)(r)) * (n) + (s))];
  free((void*)B);
}

/* 校验输出，读取对角线特征值及残余非对角元计算 Checksum */
static void print_array(int n, long double *A) {
  int i, j;
  long double sumsq = 0.0L;
  long double count = 0.0L;
  long double diag_abs = 0.0L;
  for (i = 0; i < n; i++) {
    diag_abs += fabsl(A[(((size_t)(i)) * (n) + (i))]);
    for (j = 0; j < n; j++) {
      long double v = A[(((size_t)(i)) * (n) + (j))];
      sumsq += v * v;
      count += 1.0L;
    }
  }
  printf("%.21Lg\n", sqrtl(sumsq / count) / (diag_abs / n + 1.0e-18L));
}

/* 核心核函数：循环雅可比特征值算法 (Cyclic Jacobi EVD) */
static void kernel_evd(int n, long double *A) {
  int i, j, k, sweep;
  int MAX_SWEEPS = 15;        /* 最大扫描次数 */
  long double EPS = 1e-14L;   /* 零阈值 */
  
  /* 在内部动态分配特征向量矩阵 V，以保证外部接口不变 */
  long double *V = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  
  /* 初始化 V 为单位矩阵 */
  for (i = 0; i < n; i++) {
    V[(((size_t)(i)) * (n) + (i))] = 1.0L;
  }

  /* 循环进行 Jacobi 旋转，逐步消去非对角元 */
  for (sweep = 0; sweep < MAX_SWEEPS; sweep++) {
    int converged = 1;

    for (i = 0; i < n - 1; i++) {
      for (j = i + 1; j < n; j++) {
        long double a_ij = A[(((size_t)(i)) * (n) + (j))];
        
        /* 若非对角元绝对值大于阈值，则进行旋转 */
        if (fabsl(a_ij) > EPS) {
          converged = 0;
          
          long double a_ii = A[(((size_t)(i)) * (n) + (i))];
          long double a_jj = A[(((size_t)(j)) * (n) + (j))];

          /* 计算旋转角度 theta 的参数 */
          long double theta = (a_jj - a_ii) / (2.0L * a_ij);
          long double t;
          if (theta >= 0.0L) {
              t = 1.0L / (theta + sqrtl(1.0L + theta * theta));
          } else {
              t = -1.0L / (-theta + sqrtl(1.0L + theta * theta));
          }
          
          long double c = 1.0L / sqrtl(1.0L + t * t);
          long double s = c * t;

          /* 更新矩阵 A 的元素 (A = R^T * A * R) */
          for (k = 0; k < n; k++) {
            if (k != i && k != j) {
              long double a_ik = A[(((size_t)(i)) * (n) + (k))];
              long double a_jk = A[(((size_t)(j)) * (n) + (k))];
              
              A[(((size_t)(i)) * (n) + (k))] = c * a_ik - s * a_jk;
              A[(((size_t)(k)) * (n) + (i))] = A[(((size_t)(i)) * (n) + (k))]; /* 保持对称性 */
              
              A[(((size_t)(j)) * (n) + (k))] = s * a_ik + c * a_jk;
              A[(((size_t)(k)) * (n) + (j))] = A[(((size_t)(j)) * (n) + (k))]; /* 保持对称性 */
            }
          }
          
          /* 更新对角线元素 (即逼近中的特征值) */
          A[(((size_t)(i)) * (n) + (i))] = c * c * a_ii - 2.0L * s * c * a_ij + s * s * a_jj;
          A[(((size_t)(j)) * (n) + (j))] = s * s * a_ii + 2.0L * s * c * a_ij + c * c * a_jj;
          
          /* 被操作的非对角元置零 */
          A[(((size_t)(i)) * (n) + (j))] = 0.0L;
          A[(((size_t)(j)) * (n) + (i))] = 0.0L;

          /* 更新特征向量矩阵 V (V = V * R) */
          for (k = 0; k < n; k++) {
            long double v_ki = V[(((size_t)(k)) * (n) + (i))];
            long double v_kj = V[(((size_t)(k)) * (n) + (j))];
            V[(((size_t)(k)) * (n) + (i))] = c * v_ki - s * v_kj;
            V[(((size_t)(k)) * (n) + (j))] = s * v_ki + c * v_kj;
          }
        }
      }
    }
    
    /* 若所有非对角元均小于阈值，则提前结束迭代 */
    if (converged) break;
  }
  
  /* 内存清理 */
  free(V);
}

int main(void) {
  int n = N;
  long double *A = (long double*)calloc((size_t)(n) * (n), sizeof(long double));

  init_array (n, A);
  
  /* 调用特征值分解 */
  kernel_evd (n, A);
  
  print_array(n, A);

  free((void*)A);
  return 0;
}