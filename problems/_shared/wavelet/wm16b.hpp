#pragma once
// sigma <= 16 かつ n <= 255 のための、1 段で引く表の u8 版。wm16.hpp の表 (位置あたり u32 の 17 個) を、数が n <= 255 に
// 収まることを使って行 17 byte にする。k 番目は、両端の行の差 d[t] = P[r][t] - P[l][t] を引いて、d[t] <= k の数を数える
// (d[t] は t について単調で d[16] = r - l > k)。t = 1..16 の 16 個は 1 本の 16 byte に収まるので、x64 は SSE2 の
// 飽和の引き算 (d - k が 0 になる所が d <= k) と比較で 1 回に数えられ、ほかは 1 つずつ比べる。
// 行の幅が 1/4 になり、作る手間も 1/4 になる。sigma > 16 と n > 255 では使えない。
#include <cstddef>
#include <vector>
#if defined(__x86_64__)
#include <emmintrin.h>
#endif
#include "wm.hpp"
namespace wavelet {
struct WM16B {
 static constexpr int STRIDE= 17;
 int n= 0;
 u32 sigma= 0;
 std::vector<unsigned char> p;  // p[i * STRIDE + t] は [0, i) の記号 t 未満の数
 // v は 0 以上 sigma 未満 (sigma は 16 以下)、n は 255 以下。
 WM16B(const std::vector<u32>& v, u32 sigma_): n(v.size()), sigma(sigma_) {
  p.resize(std::size_t(n + 1) * STRIDE);
  int acc[STRIDE]= {};
  for(int i= 0; i <= n; ++i) {
   unsigned char* row= p.data() + std::size_t(i) * STRIDE;
   for(int t= 0; t < 17; ++t) row[t]= static_cast<unsigned char>(acc[t]);
   if(i < n)
    for(int t= int(v[i]) + 1; t < 17; ++t) ++acc[t];
  }
 }
 // [l, r) の小さい方から k 番目の値の順位。0 <= k < r - l。
 u32 kth(int l, int r, int k) const {
#if defined(__x86_64__)
  const unsigned char *pl= p.data() + std::size_t(l) * STRIDE + 1, *pr= p.data() + std::size_t(r) * STRIDE + 1;
  const __m128i a= _mm_loadu_si128(reinterpret_cast<const __m128i*>(pl)), b= _mm_loadu_si128(reinterpret_cast<const __m128i*>(pr));
  const __m128i d= _mm_sub_epi8(b, a);                                     // d >= 0 なので u8 の引き算で足りる
  const __m128i nz= _mm_subs_epu8(d, _mm_set1_epi8(static_cast<char>(k)));  // d <= k の所だけ 0 になる
  const unsigned le= unsigned(_mm_movemask_epi8(_mm_cmpeq_epi8(nz, _mm_setzero_si128())));
  return u32(__builtin_popcount(le));
#else
  const unsigned char *pl= p.data() + std::size_t(l) * STRIDE, *pr= p.data() + std::size_t(r) * STRIDE;
  int v= 0;
  for(int t= 1; t <= 16; ++t) v+= int(int(pr[t]) - int(pl[t]) <= k);
  return u32(v);
#endif
 }
};
}
