/**
 * QR Decomposition using Householder Reflections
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

/* --- 改写后的核心核函数：Householder QR --- */
static void kernel_gramschmidt(int m, int n, long double *A, long double *R, long double *Q) {
  int i, j, k;
  /* tau 用于记录 Householder 标量因子， LAPACK 标准做法 */
  long double *tau = (long double*)malloc((size_t)(n) * sizeof(long double));

  /* 第一步：利用 Householder 反射对 A 进行原地计算 */
  for (k = 0; k < n; k++) {
    long double nrm_sq = 0.0L;
    for (i = k; i < m; i++) 
      nrm_sq += A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(i)) * (n) + (k))];

    long double alpha = sqrtl(nrm_sq);
    /* 引入符号判断，防止严重相减相消(Catastrophic Cancellation) */
    if (A[(((size_t)(k)) * (n) + (k))] > 0.0L) alpha = -alpha;

    long double u_k = A[(((size_t)(k)) * (n) + (k))] - alpha;
    long double nrm_u = sqrtl(fabsl(-2.0L * alpha * u_k));

    if (nrm_u > 0.0L) {
      /* 原地存储 Householder 向量 v */
      A[(((size_t)(k)) * (n) + (k))] = u_k / nrm_u;
      for (i = k + 1; i < m; i++) A[(((size_t)(i)) * (n) + (k))] /= nrm_u;
      tau[k] = 2.0L;

      /* 将 H 应用到右侧剩余的子矩阵 */
      for (j = k + 1; j < n; j++) {
        long double dot = 0.0L;
        for (i = k; i < m; i++) dot += A[(((size_t)(i)) * (n) + (k))] * A[(((size_t)(i)) * (n) + (j))];
        for (i = k; i < m; i++) A[(((size_t)(i)) * (n) + (j))] -= tau[k] * dot * A[(((size_t)(i)) * (n) + (k))];
      }
    } else {
      tau[k] = 0.0L;
    }
    /* 记录 R 的对角线 */
    R[(((size_t)(k)) * (n) + (k))] = alpha;
  }

  /* 第二步：从更新后的 A 中提取上三角矩阵 R */
  for (i = 0; i < n; i++) {
    for (j = i + 1; j < n; j++) {
      if (i < m) R[(((size_t)(i)) * (n) + (j))] = A[(((size_t)(i)) * (n) + (j))];
    }
  }

  /* 第三步：通过逆向累乘计算正交矩阵 Q */
  for (i = 0; i < m; i++) {
    for (j = 0; j < n; j++) {
      Q[(((size_t)(i)) * (n) + (j))] = (i == j) ? 1.0L : 0.0L; /* 初始化为单位矩阵 */
    }
  }

  /* Q = H_1 * H_2 * ... * H_n * I */
  for (k = n - 1; k >= 0; k--) {
    if (tau[k] > 0.0L) {
      for (j = k; j < n; j++) {
        long double dot = 0.0L;
        for (i = k; i < m; i++) dot += A[(((size_t)(i)) * (n) + (k))] * Q[(((size_t)(i)) * (n) + (j))];
        for (i = k; i < m; i++) Q[(((size_t)(i)) * (n) + (j))] -= tau[k] * dot * A[(((size_t)(i)) * (n) + (k))];
      }
    }
  }
  free(tau);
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