/**
 * QR Decomposition using Givens Rotations
 * Compatible with PolyBench/C gramschmidt.c structure
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const int M = 1000;
static const int N = 1200;

/* --- 完全保留的原版函数 --- */
static void init_array(int m, int n, long double *A, long double *R, long double *Q) {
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

static void print_array(int m, int n, long double *A, long double *R, long double *Q) {
  int i, j;
  long double sumsq_a = 0.0L, sumabs_a = 0.0L, count_a = 0.0L;
  long double sumsq_q = 0.0L, sumabs_q = 0.0L, count_q = 0.0L;
  long double sumsq_r = 0.0L, sumabs_r = 0.0L, count_r = 0.0L;
  for (i = 0; i < m; i++)
    for (j = 0; j < n; j++) {
      long double a = A[(((size_t)(i)) * (n) + (j))];
      long double q = Q[(((size_t)(i)) * (n) + (j))];
      sumsq_a += a * a; sumabs_a += fabsl(a); count_a += 1.0L;
      sumsq_q += q * q; sumabs_q += fabsl(q); count_q += 1.0L;
    }
  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++) {
        long double r = R[(((size_t)(i)) * (n) + (j))];
        sumsq_r += r * r; sumabs_r += fabsl(r); count_r += 1.0L;
    }
  printf("%.21Lg\n",
         (sqrtl(sumsq_a / count_a) / (sumabs_a / count_a + 1.0e-18L) +
          sqrtl(sumsq_q / count_q) / (sumabs_q / count_q + 1.0e-18L) +
          sqrtl(sumsq_r / count_r) / (sumabs_r / count_r + 1.0e-18L)) / 3.0L);
}

/* --- 改写后的核心核函数：Givens QR --- */
static void kernel_gramschmidt(int m, int n, long double *A, long double *R, long double *Q) {
  int i, j, k;
  
  /* 分配数组用于暂存所有的 Cosine 和 Sine 旋转因子，
     由于 PolyBench 的 N, M 为固定尺度，动态分配毫无压力 */
  int max_rotations = m * n;
  long double *C = (long double*)malloc((size_t)(max_rotations) * sizeof(long double));
  long double *S = (long double*)malloc((size_t)(max_rotations) * sizeof(long double));
  int rot_idx = 0;

  /* 第一步：从底向上，利用旋转矩阵 G 逐个消除下三角元素 */
  for (j = 0; j < n; j++) {
    for (i = m - 1; i > j; i--) {
      long double a = A[(((size_t)(i - 1)) * (n) + (j))];
      long double b = A[(((size_t)(i)) * (n) + (j))];
      long double r_norm = sqrtl(a * a + b * b);
      long double c = 1.0L, s = 0.0L;

      if (r_norm > 0.0L) {
        c = a / r_norm;
        s = b / r_norm;
      }
      
      /* 保存当前旋转因子以备构建 Q 时使用 */
      C[rot_idx] = c;
      S[rot_idx] = s;
      rot_idx++;

      /* 将旋转应用到原矩阵 A 对应行的所有元素 (k >= j) */
      for (k = j; k < n; k++) {
        long double A_im1 = A[(((size_t)(i - 1)) * (n) + (k))];
        long double A_i   = A[(((size_t)(i)) * (n) + (k))];
        A[(((size_t)(i - 1)) * (n) + (k))] = c * A_im1 + s * A_i;
        A[(((size_t)(i)) * (n) + (k))]     = -s * A_im1 + c * A_i;
      }
    }
  }

  /* 第二步：从更新完成的 A 中提取上三角矩阵 R */
  for (i = 0; i < n; i++) {
    for (j = i; j < n; j++) {
      if (i < m) R[(((size_t)(i)) * (n) + (j))] = A[(((size_t)(i)) * (n) + (j))];
    }
  }

  /* 第三步：通过存储的旋转系数逆向还原出 Q 矩阵 */
  for (i = 0; i < m; i++) {
    for (j = 0; j < n; j++) {
      Q[(((size_t)(i)) * (n) + (j))] = (i == j) ? 1.0L : 0.0L;
    }
  }

  /* 逆序回溯并应用旋转因子，逻辑上等价于 Q = G_1^T * G_2^T * ... * G_last^T */
  int current_rot = rot_idx - 1;
  for (j = n - 1; j >= 0; j--) {
    for (i = j + 1; i < m; i++) {
      long double c = C[current_rot];
      long double s = S[current_rot];
      current_rot--;

      /* 将 G^T 应用于 Q 的对应行 */
      for (k = 0; k < n; k++) {
        long double Q_im1 = Q[(((size_t)(i - 1)) * (n) + (k))];
        long double Q_i   = Q[(((size_t)(i)) * (n) + (k))];
        Q[(((size_t)(i - 1)) * (n) + (k))] = c * Q_im1 - s * Q_i;
        Q[(((size_t)(i)) * (n) + (k))]     = s * Q_im1 + c * Q_i;
      }
    }
  }
  
  free(C);
  free(S);
}

int main(void) {
  int m = M; int n = N;
  long double *A = (long double*)calloc((size_t)(m) * (n), sizeof(long double));
  long double *R = (long double*)calloc((size_t)(n) * (n), sizeof(long double));
  long double *Q = (long double*)calloc((size_t)(m) * (n), sizeof(long double));
  init_array (m, n, A, R, Q);
  kernel_gramschmidt (m, n, A, R, Q);
  print_array(m, n, A, R, Q);
  free((void*)A); free((void*)R); free((void*)Q);
  return 0;
}