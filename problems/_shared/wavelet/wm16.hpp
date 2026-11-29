#pragma once
// 値の種類が 16 以下の列のための、段を 1 つにする形。8 分の形 (wm8.hpp) は、段の数が 4 分の形より減らない sigma
// (1 以上 4 以下と、9 以上 16 以下) では 4 分の形より遅い。そのときだけこちらに入る道を作るための核。
// 位置 i ごとに、[0, i) の記号 t 未満の数 P[i][t] (t = 0..16) を u32 で持つ。k 番目は、両端の行の差
// d[t] = P[r][t] - P[l][t] を 1 回引くと、d[t] は t について単調で d[0] = 0、d[16] = r - l > k なので、
// d[t] <= k となる t の数がそのまま記号になる。段を下りないので、待つ読み出しは 1 回で済む。
// 1 行は 18 個 (t = 0..16 と、32 byte ずつの読み出しのはみ出しの詰め)。sigma より大きい t の欄は、
// どの要素も t 未満なので i になり、t = 1..16 の 16 個を sigma に依らず同じ形で比べられる (sigma < 16 の t は
// 必ず d[t] = r - l > k になるので、記号として選ばれない)。x64 は AVX2 で 8 個ずつ引き算と比較をし、ほかは 1 つずつ比べる。
// 作る手間は位置あたり 17 個の書き込みで、n に対して O(sigma n)。問い合わせが少ないと作る分が勝つ。
#include <cstddef>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif
#include "wm.hpp"
namespace wavelet {
template <bool UseAvx= true> struct WM16 {
 static constexpr int STRIDE= 18;
 int n= 0;
 u32 sigma= 0;
 Vec<u32> p;  // p[i * STRIDE + t] は [0, i) の記号 t 未満の数。t > sigma は i
 // v は 0 以上 sigma 未満 (sigma は 16 以下)。
 WM16(const std::vector<u32>& v, u32 sigma_): n(v.size()), sigma(sigma_) {
  p.resize(std::size_t(n + 1) * STRIDE);
  u32 acc[STRIDE]= {};
  for(int i= 0; i <= n; ++i) {
   u32* row= p.data() + std::size_t(i) * STRIDE;
   for(int t= 0; t < 17; ++t) row[t]= acc[t];
   if(i < n)
    for(int t= int(v[i]) + 1; t < 17; ++t) ++acc[t];
  }
 }
 // [l, r) の小さい方から k 番目の値の順位。0 <= k < r - l。
 u32 kth(int l, int r, int k) const {
#if defined(__AVX2__)
  if constexpr(UseAvx) {
   const u32 *pl= p.data() + std::size_t(l) * STRIDE + 1, *pr= p.data() + std::size_t(r) * STRIDE + 1;
   const __m256i kk= _mm256_set1_epi32(k);
   const __m256i a0= _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pl)), a1= _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pl + 8));
   const __m256i b0= _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pr)), b1= _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pr + 8));
   const __m256i m0= _mm256_cmpgt_epi32(_mm256_sub_epi32(b0, a0), kk), m1= _mm256_cmpgt_epi32(_mm256_sub_epi32(b1, a1), kk);
   const unsigned gt= unsigned(_mm256_movemask_ps(_mm256_castsi256_ps(m0))) | unsigned(_mm256_movemask_ps(_mm256_castsi256_ps(m1))) << 8;
   return u32(16 - __builtin_popcount(gt));
  }
#endif
  const u32 *pl= p.data() + std::size_t(l) * STRIDE, *pr= p.data() + std::size_t(r) * STRIDE;
  int v= 0;
  for(int t= 1; t <= 16; ++t) v+= int(int(pr[t]) - int(pl[t]) <= k);
  return u32(v);
 }
};
}
