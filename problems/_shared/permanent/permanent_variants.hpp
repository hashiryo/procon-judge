#pragma once
// パーマネントの書き比べ用の写し。procon-judge の self-permanent の手元の値で比べた。
//
//   ryser_gray: 素直な Ryser (Gray 符号の順)。行の和を 1 列ずつ足し引きし、n 個の積を取る。
//               作業領域は O(n)。T に和、積、0、1 と引き算が要る。
//   bitdp:      列の部分集合の bit DP。dp[S] = Σ_{j ∈ S} dp[S \ {j}] a[|S| − 1][j] で、答えは dp[全列]。
//               作業領域は 2^n 個の T。T は和と積と 0 と 1 だけでよい (半環でも使える)。
//               積の回数は n 2^{n-1} で、Ryser のおよそ半分。
//   zmod_simd:  ZMod の法が奇数のときの Ryser の AVX2 版 (arm などは SIMDe)。列を下の s 列
//               (s = min(4, n)) と上の残りに分け、下の部分集合を Gray 符号の順に 4 個ずつ 4 本の
//               u64 の列に載せ、上の部分集合ごとに行の和を足して積を取る。下の 16 個は 4 本の積の鎖で
//               同時に回す。値は Montgomery の表現で持ち、vpmuludq と Montgomery の還元で積を取る。
//               積は 2M 未満のまま回し、最後に 1 回だけ M を引く。
// 手元 (Apple M2 Max、SIMDe、load average 9 から 11) の self-permanent の seed_015 (n = 20 の行列 3 個) では、
// ryser_gray<ZMod> が 211 ms、bitdp<ZMod> が 60 ms、zmod_simd が 41 ms、素直な Ryser (u32 の剰余) が 175 ms だった。
// 16 ケースの合計は 574 ms、163 ms、111 ms、481 ms だった。
#ifdef __x86_64__
#include <immintrin.h>
#else
#include <simde/x86/avx2.h>
#endif
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

template <class T> T permanent_ryser_gray(const std::vector<std::vector<T>> &a) {
  const int n = (int)a.size();
  if (n == 0) return T(1);
  std::vector<T> r(n, T(0));
  T total = T(0);
  const unsigned N = 1u << n;
  for (unsigned i = 1; i < N; ++i) {
    const unsigned g = i ^ (i >> 1);
    const int j = __builtin_ctz(i);
    if (g >> j & 1) {
      for (int k = 0; k < n; ++k) r[k] += a[k][j];
    } else {
      for (int k = 0; k < n; ++k) r[k] -= a[k][j];
    }
    T prod = T(1);
    for (int k = 0; k < n; ++k) prod *= r[k];
    if (__builtin_parity(g)) total -= prod;
    else total += prod;
  }
  if (n & 1) total = -total;
  return total;
}

template <class T> T permanent_bitdp(const std::vector<std::vector<T>> &a) {
  const int n = (int)a.size();
  if (n == 0) return T(1);
  const unsigned N = 1u << n;
  std::vector<T> dp(N, T(0));
  dp[0] = T(1);
  for (unsigned S = 1; S < N; ++S) {
    const int r = __builtin_popcount(S) - 1;
    T acc = T(0);
    for (unsigned t = S; t; t &= t - 1) {
      const int j = __builtin_ctz(t);
      acc += dp[S ^ (1u << j)] * a[r][j];
    }
    dp[S] = acc;
  }
  return dp[N - 1];
}

namespace permanent_variants {
using u32 = unsigned;
using u64 = unsigned long long;
struct SimdConsts {
  __m256i M1, NIV, R;
  u32 niv;
  explicit SimdConsts(u32 m) : M1(_mm256_set1_epi64x((long long)m)) {
    u32 x = m;
    for (int i = 0; i < 5; ++i) x *= 2 - m * x;
    niv = u32(-x);
    NIV = _mm256_set1_epi64x((long long)niv);
    R = _mm256_set1_epi64x((long long)u32((u64(1) << 32) % m));
  }
};
inline u32 hsum4(__m256i acc, u32 m) {
  const __m128i s = _mm_add_epi64(_mm256_castsi256_si128(acc), _mm256_extracti128_si256(acc, 1));
  const u32 e = (u32)_mm_cvtsi128_si32(s), o = (u32)_mm_cvtsi128_si32(_mm_unpackhi_epi64(s, s));
  const u32 eo = e >= m ? e - m : e, oo = o >= m ? o - m : o;
  return eo >= oo ? eo - oo : eo + m - oo;
}
inline u32 prod4(const u64 *__restrict low, const u32 *__restrict base, int n, int L, int g, const SimdConsts &k, u32 m) {
  __m256i a = k.R;
  for (int i = 0; i < n; ++i) {
    const __m256i v = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)(low + std::size_t(i) * L + 4 * g)),
                                       _mm256_set1_epi32((int)base[i]));
    const __m256i p = _mm256_mul_epu32(a, v);
    const __m256i t = _mm256_mul_epu32(p, k.NIV);
    const __m256i u = _mm256_add_epi64(p, _mm256_mul_epu32(t, k.M1));
    a = _mm256_shuffle_epi32(u, 0xF5);
  }
  a = _mm256_min_epu32(a, _mm256_sub_epi32(a, k.M1));
  return hsum4(a, m);
}
inline u32 prod8(const u64 *__restrict low, const u32 *__restrict base, int n, int L, int g, const SimdConsts &k, u32 m) {
  __m256i a0 = k.R, a1 = k.R;
  for (int i = 0; i < n; ++i) {
    const __m256i b = _mm256_set1_epi32((int)base[i]);
    const u64 *row = low + std::size_t(i) * L + 4 * g;
    const __m256i v0 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)row), b);
    const __m256i v1 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)(row + 4)), b);
    const __m256i p0 = _mm256_mul_epu32(a0, v0), p1 = _mm256_mul_epu32(a1, v1);
    const __m256i t0 = _mm256_mul_epu32(p0, k.NIV), t1 = _mm256_mul_epu32(p1, k.NIV);
    const __m256i u0 = _mm256_add_epi64(p0, _mm256_mul_epu32(t0, k.M1));
    const __m256i u1 = _mm256_add_epi64(p1, _mm256_mul_epu32(t1, k.M1));
    a0 = _mm256_shuffle_epi32(u0, 0xF5), a1 = _mm256_shuffle_epi32(u1, 0xF5);
  }
  a0 = _mm256_min_epu32(a0, _mm256_sub_epi32(a0, k.M1));
  a1 = _mm256_min_epu32(a1, _mm256_sub_epi32(a1, k.M1));
  const u32 d = hsum4(a0, m) + hsum4(a1, m);
  return d >= m ? d - m : d;
}
// 4 組 (16 個の下の部分集合、L = 16) を同時に回す。積の鎖を 4 本にして待ち時間を隠す。
inline u32 prod16(const u64 *__restrict low, const u32 *__restrict base, int n, const SimdConsts &k, u32 m) {
  __m256i a0 = k.R, a1 = k.R, a2 = k.R, a3 = k.R;
  for (int i = 0; i < n; ++i) {
    const __m256i b = _mm256_set1_epi32((int)base[i]);
    const u64 *row = low + std::size_t(i) * 16;
    const __m256i v0 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)row), b);
    const __m256i v1 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)(row + 4)), b);
    const __m256i v2 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)(row + 8)), b);
    const __m256i v3 = _mm256_add_epi64(_mm256_loadu_si256((const __m256i *)(row + 12)), b);
    const __m256i p0 = _mm256_mul_epu32(a0, v0), p1 = _mm256_mul_epu32(a1, v1);
    const __m256i p2 = _mm256_mul_epu32(a2, v2), p3 = _mm256_mul_epu32(a3, v3);
    const __m256i t0 = _mm256_mul_epu32(p0, k.NIV), t1 = _mm256_mul_epu32(p1, k.NIV);
    const __m256i t2 = _mm256_mul_epu32(p2, k.NIV), t3 = _mm256_mul_epu32(p3, k.NIV);
    const __m256i u0 = _mm256_add_epi64(p0, _mm256_mul_epu32(t0, k.M1));
    const __m256i u1 = _mm256_add_epi64(p1, _mm256_mul_epu32(t1, k.M1));
    const __m256i u2 = _mm256_add_epi64(p2, _mm256_mul_epu32(t2, k.M1));
    const __m256i u3 = _mm256_add_epi64(p3, _mm256_mul_epu32(t3, k.M1));
    a0 = _mm256_shuffle_epi32(u0, 0xF5), a1 = _mm256_shuffle_epi32(u1, 0xF5);
    a2 = _mm256_shuffle_epi32(u2, 0xF5), a3 = _mm256_shuffle_epi32(u3, 0xF5);
  }
  a0 = _mm256_min_epu32(a0, _mm256_sub_epi32(a0, k.M1));
  a1 = _mm256_min_epu32(a1, _mm256_sub_epi32(a1, k.M1));
  a2 = _mm256_min_epu32(a2, _mm256_sub_epi32(a2, k.M1));
  a3 = _mm256_min_epu32(a3, _mm256_sub_epi32(a3, k.M1));
  u32 d = hsum4(a0, m) + hsum4(a1, m);
  if (d >= m) d -= m;
  u32 e = hsum4(a2, m) + hsum4(a3, m);
  if (e >= m) e -= m;
  d += e;
  return d >= m ? d - m : d;
}
}  // namespace permanent_variants

inline unsigned permanent_zmod_simd(int n, const std::vector<std::vector<unsigned>> &a, unsigned M) {
  using namespace permanent_variants;
  if (n == 0) return 1 % M;
  if (n == 1) return a[0][0] % M;
  const u32 R = u32((u64(1) << 32) % M);
  const SimdConsts k(M);
  std::vector<u32> cols(std::size_t(n) * n);
  for (int j = 0; j < n; ++j)
    for (int i = 0; i < n; ++i) cols[std::size_t(j) * n + i] = u32(u64(a[i][j] % M) * R % M);
  const u32 s = n < 4 ? u32(n) : 4u, L = 1u << s;
  const int nu = n - int(s), ng = int(L >> 2);
  std::vector<u64> low(std::size_t(n) * L);
  for (int i = 0; i < n; ++i) {
    u64 *li = low.data() + std::size_t(i) * L;
    u32 cur = 0;
    li[0] = 0;
    for (u32 t = 1; t < L; ++t) {
      const int j = __builtin_ctz(t);
      const u32 x = cols[std::size_t(j) * n + i];
      if ((t ^ (t >> 1)) >> j & 1) {
        cur += x;
        if (cur >= M) cur -= M;
      } else cur = cur >= x ? cur - x : cur + M - x;
      li[t] = cur;
    }
  }
  std::vector<u32> base(n, 0);
  u32 total = 0;
  const u32 NU = 1u << nu;
  for (u32 u = 0; u < NU; ++u) {
    if (u) {
      const int jb = __builtin_ctz(u);
      const u32 *c = cols.data() + std::size_t(int(s) + jb) * n;
      if ((u ^ (u >> 1)) >> jb & 1) {
        for (int i = 0; i < n; ++i) {
          const u32 v = base[i] + c[i];
          base[i] = v >= M ? v - M : v;
        }
      } else {
        for (int i = 0; i < n; ++i) {
          const u32 x = c[i];
          base[i] = base[i] >= x ? base[i] - x : base[i] + M - x;
        }
      }
    }
    u32 su = 0;
    if (ng == 1) su = prod4(low.data(), base.data(), n, int(L), 0, k, M);
    else if (ng == 4) su = prod16(low.data(), base.data(), n, k, M);
    else
      for (int g = 0; g < ng; g += 2) {
        su += prod8(low.data(), base.data(), n, int(L), g, k, M);
        if (su >= M) su -= M;
      }
    if (u & 1) total = total >= su ? total - su : total + M - su;
    else {
      total += su;
      if (total >= M) total -= M;
    }
  }
  u32 t = total * k.niv;
  u32 res = u32((u64(total) + u64(t) * M) >> 32);
  if (res >= M) res -= M;
  if (n & 1) res = res ? M - res : 0;
  return res;
}
