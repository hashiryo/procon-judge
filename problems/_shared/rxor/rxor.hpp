#pragma once
// RangeXorBasis (u32) の書き比べ。写しを B 個おきに持ち、残りの元 (B - 1 個以下) を AVX2 の 8 本ずつで消す。
// B = 1 は接頭辞ごとに全部の写しを持ち、残りの元が無い。
#include <algorithm>
#include <cstddef>
#include <vector>
#include "neo/base/core/linalg/XorBasis.hpp"
#include "neo/base/core/util/simd.hpp"

template <int B, bool SIMD = true> class RangeXorBasisB {
  static_assert(B == 1 || B == 8 || B == 16);
  int n = 0, L = 0;
  std::vector<u32> a, sb;
  std::vector<int> sp;

 public:
  explicit RangeXorBasisB(const std::vector<u32> &a_) : n(a_.size()), a(a_) {
    u32 all = 0;
    for (u32 x : a) all |= x;
    L = all ? xor_basis_internal::top(all) + 1 : 0;
    const std::size_t ns = n / B + 1;
    sb.assign(ns * L, 0), sp.assign(ns * L, -1);
    u32 b[32]{};
    int p[32];
    std::fill(p, p + 32, -1);
    for (int i = 0; i < n; ++i) {
      u32 x = a[i];
      int pos = i;
      for (int h = x ? xor_basis_internal::top(x) : 0; x && pos >= 0; --h) {
        const u32 bh = b[h];
        const int ph = p[h], hm = -int(x >> h & 1), sm = hm & -int(pos > ph);
        b[h] = bh ^ ((x ^ bh) & (0u - u32(sm & 1))), p[h] = ph ^ ((pos ^ ph) & sm);
        pos = std::min(pos, ph ^ ((ph ^ 0x7fffffff) & ~hm)), x = std::min(x, x ^ bh);
      }
      if ((i + 1) % B == 0) {
        const std::size_t o = std::size_t(i + 1) / B * L;
        std::copy(b, b + L, sb.begin() + o), std::copy(p, p + L, sp.begin() + o);
      }
    }
  }

  u32 max_xor(int l, int r, u32 x = 0) const {
    if constexpr (B == 1) {
      const u32 *b = sb.data() + std::size_t(r) * L;
      const int *p = sp.data() + std::size_t(r) * L;
      for (int h = L; h--;) x = std::max(x, x ^ (b[h] & (0u - u32(p[h] >= l))));
      return x;
    } else {
      const int k = r / B, s = std::max(k * B, l), ne = std::max(r - s, 0);
      alignas(32) u32 e[16] = {};
      for (int t = 0; t < ne; ++t) e[t] = a[s + t];
      if constexpr (!SIMD) {
        if (l < k * B) {
          const u32 *b = sb.data() + std::size_t(k) * L;
          const int *p = sp.data() + std::size_t(k) * L;
          for (int h = L; h--;) {
            const u32 m = b[h] & (0u - u32(p[h] >= l));
            x = std::max(x, x ^ m);
            for (int t = 0; t < ne; ++t) e[t] = std::min(e[t], e[t] ^ m);
          }
        }
      } else if (l < k * B) {
        const u32 *b = sb.data() + std::size_t(k) * L;
        const int *p = sp.data() + std::size_t(k) * L;
        __m256i E0 = _mm256_load_si256((const __m256i *)e), E1 = _mm256_load_si256((const __m256i *)(e + 8));
        __m256i C = _mm256_set1_epi32(31 - L);
        const __m256i one = _mm256_set1_epi32(1);
        auto step = [&](__m256i &E, __m256i M) {
          E = _mm256_castps_si256(_mm256_blendv_ps(_mm256_castsi256_ps(E), _mm256_castsi256_ps(_mm256_xor_si256(E, M)), _mm256_castsi256_ps(_mm256_sllv_epi32(E, C))));
        };
        for (int h = L; h--;) {
          const u32 m = b[h] & (0u - u32(p[h] >= l));
          x = std::max(x, x ^ m);
          const __m256i M = _mm256_set1_epi32(int(m));
          C = _mm256_add_epi32(C, one);
          step(E0, M);
          if (B == 16 && ne > 8) step(E1, M);
        }
        _mm256_store_si256((__m256i *)e, E0), _mm256_store_si256((__m256i *)(e + 8), E1);
      }
      for (int t = 1; t < ne; ++t) {
        u32 y = e[t];
        for (int q = 0; q < t; ++q) y = std::min(y, y ^ e[q]);
        e[t] = y;
      }
      for (int t = 0; t < ne; ++t) x = std::max(x, x ^ e[t]);
      return x;
    }
  }
};
