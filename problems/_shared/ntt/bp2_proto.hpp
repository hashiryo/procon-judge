#pragma once
// 試作 2: 合成と合成の逆のための、核に足す口 (procon-judge の _shared に置く仮の実装)。
//  口 3 (積を逆変換の葉で取る): A(x) B(-x) の偶数次の部分の変換を作り、その逆変換の係数までを 1 回で書く
//    (even_idft_product)。even_dft と idft の入口 (to_mont) をまとめ、積の配列の往復を省く。
//  口 4 (pruned の逆変換): 出力の bit b が立った位置を書かない逆変換 (idft_bit_clear)。
//    合成の倍々の道の idft は、行の前半 (x <= mn) しか使わない (bit b = log2(歩幅/2) が 0 の列だけ)。
// 並びと値の表現は核の dft / idft と同じ (4 進の桁の逆、入口で Montgomery、出口で戻す)。
// AVX2 か SIMDe が無いときは、Ntt::idft を呼ぶだけの正しい版に落ちる。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/ntt/bp_proto.hpp"

#if !defined(NEO_NTT_SCALAR) && (defined(__AVX2__) || defined(SIMDE_ENABLE_NATIVE_ALIASES))
#define NEO_BP2_SIMD 1
#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#define NEO_BP2_PUSHED 1
#endif

namespace neo_bp2 {
#if defined(NEO_BP2_SIMD)
namespace det {
using namespace neo_ntt_avx2_internal;

// 逆変換の 1 段 (len の段)。出力の bit b (L = 2^b) が立った位置は書かない。
// DIT では、段 len の 4 つの出力 q + j + t*h (q は len おきのブロックの先頭、j < h = len/4) は、
// index の 2 桁 (log2 h, log2 h + 1) が (0,0),(0,1),(1,0),(1,1) になる。
//  - h > L: bit b は 4 つとも同じ (j の bit b と q の bit b の和)。立っていれば蝶ごと飛ばす。
//  - h == L / 2: 上の桁が bit b。q + j と q + j + h だけ書く (q は 4h の倍数、j < L なので、bit b は桁で決まる)。
//  - h == L: 下の桁が bit b。q + j と q + j + 2h だけ書く。
//  - h < L / 2: 段が桁より下なので、書かない場所を作れない。全部書く (下の段の値を桁の段が読むため)。
template <unsigned P> void idft_stage_vec_pruned(u32* d, int n, int len, int L) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, true);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& ii= ii_vec<P>();
 const V imw= vsplat<P>(ii_scalar<P>() * mc<P>::ni);
 const bool prune_stage= h > L, keep_lo= L == 2 * h, keep_odd= L == h;
 for (int b= 0; b < n; b+= len) {
  u32* q= d + b;
  for (int jv= 0; jv < hv; ++jv) {
   const int j= jv << 3;
   u32* p= q + j;
   if (prune_stage && ((b + j) & L)) continue;
   const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
   const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
   const V u0= vload<P>(p);
   const V y1= vmult<P>(vload<P>(p + h), w1, g1);
   const V y2= vmult<P>(vload<P>(p + 2 * h), w2, g2);
   const V y3= vmult<P>(vload<P>(p + 3 * h), w3, g3);
   const V t0= vlow<P>(vplus<P>(u0, y2)), t2v= vlow<P>(vdiff<P>(u0, y2));
   const V t1v= vlow<P>(vplus<P>(y1, y3)), t3v= vmults<P>(vdiff<P>(y1, y3), ii, imw);
   if (keep_lo) {
    vstore<P>(p, vlow<P>(vplus<P>(t0, t1v)));
    vstore<P>(p + h, vlow<P>(vplus<P>(t2v, t3v)));
   } else if (keep_odd) {
    vstore<P>(p, vlow<P>(vplus<P>(t0, t1v)));
    vstore<P>(p + 2 * h, vlow<P>(vdiff<P>(t0, t1v)));
   } else {
    vstore<P>(p, vlow<P>(vplus<P>(t0, t1v)));
    vstore<P>(p + h, vlow<P>(vplus<P>(t2v, t3v)));
    vstore<P>(p + 2 * h, vlow<P>(vdiff<P>(t0, t1v)));
    vstore<P>(p + 3 * h, vlow<P>(vdiff<P>(t2v, t3v)));
   }
  }
 }
}

// 出力の bit b が 0 の位置だけに c を掛ける (n は 2L の倍数)。
template <unsigned P> void scale_runs(u32* d, int n, int L, u32 c) {
 for (int i= 0; i < n; i+= 2 * L) scale_by<P>(d + i, L, c);
}
}  // namespace det
#endif

// Montgomery の表現のまま、出力の bit b が立った位置を書かない逆変換。ほかの位置には 1/n が掛かる。
// b < 0 か、pruned にできない大きさのときは、全部を回す (答えは同じ)。
template <unsigned P> static void idft_mont_bit_clear(unsigned* d, int n, int b) {
#if defined(NEO_BP2_SIMD)
 if (n <= 1) return;
 if (b < 0) {
  neo_ntt_avx2_internal::idft_stages<P>(d, n);
  neo_ntt_avx2_internal::scale_by<P>(d, n, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
  return;
 }
 int tile= n;
 while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
 const int L= 1 << b;
 if (4 * L >= n || n <= tile) {  // 桁の段より上の段が無いと pruned にしても得でない
  neo_ntt_avx2_internal::idft_stages<P>(d, n);
  neo_ntt_avx2_internal::scale_by<P>(d, n, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
  return;
 }
 for (int bb= 0; bb < n; bb+= tile) neo_ntt_avx2_internal::idft_stages_small<P>(d + bb, tile);
 for (int len= tile<< 2; len <= n; len<<= 2) det::idft_stage_vec_pruned<P>(d, n, len, L);
 det::scale_runs<P>(d, n, L, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
#else
 (void)d, (void)n, (void)b;  // SIMD の道からのみ呼ぶ
#endif
}

// ふつうの表現の逆変換で、出力の bit b が立った位置を書かない。
template <unsigned P> static void idft_bit_clear(ZMod<P>* a, int n, int b) {
#if defined(NEO_BP2_SIMD)
 if (n <= 1) return;
 assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0 && b >= 0 && b < 31);
 unsigned* d= reinterpret_cast<unsigned*>(a);
 neo_ntt_avx2_internal::to_mont<P>(d, n);
 idft_mont_bit_clear<P>(d, n, b);
#else
 (void)b;
 Ntt::idft(a, n);
#endif
}

#if defined(NEO_BP2_SIMD)
// 偶数次の部分の積の変換を作る (Montgomery で書く)。ADJ は対の取り方 (位置 2j と 2j + 1 か、i と i + 2)。
template <unsigned P, bool ADJ> static void even_product_vec(unsigned* o, const unsigned* A, const unsigned* B, const unsigned* M, int Lc, bool square) {
 using namespace neo_ntt_avx2_internal;
 const int half= Lc >> 1;
 const V r2v= vsplat<P>(mc<P>::r2);
 const V h2v= vsplat<P>(smont<P>(u32((P + 1) / 2)));  // Montgomery の 1/2
 const auto pairsh= [](V v) { return _mm256_shuffle_epi32(v, ADJ ? _MM_SHUFFLE(2, 3, 0, 1) : _MM_SHUFFLE(1, 0, 3, 2)); };
 const auto pack4= [](V x) {  // 残す 4 レーンを 128 bit に寄せる
  const __m128i lo= _mm256_castsi256_si128(x), hi= _mm256_extracti128_si256(x, 1);
  if constexpr (!ADJ) return _mm_unpacklo_epi64(lo, hi);  // 0,1,4,5
  else {
   const __m128i a4= _mm_shuffle_epi32(lo, _MM_SHUFFLE(2, 0, 2, 0));
   const __m128i b4= _mm_shuffle_epi32(hi, _MM_SHUFFLE(2, 0, 2, 0));
   return _mm_unpacklo_epi64(a4, b4);  // 0,2,4,6
  }
 };
 int t= 0;
 for (; t + 16 <= Lc; t+= 16) {
  const V va0= vmuls<P>(vload<P>(A + t), r2v), vb0= vmuls<P>(vload<P>(B + t), r2v);
  const V va1= vmuls<P>(vload<P>(A + t + 8), r2v), vb1= vmuls<P>(vload<P>(B + t + 8), r2v);
  V p0= vmul<P>(va0, pairsh(vb0)), p1= vmul<P>(va1, pairsh(vb1));
  if (M) {  // 位置ごとの乗数 (合成の逆の奇数の段)。位置 l の項に M[l] を掛ける
   p0= vmul<P>(p0, vmuls<P>(vload<P>(M + t), r2v)), p1= vmul<P>(p1, vmuls<P>(vload<P>(M + t + 8), r2v));
  }
  p0= vplus<P>(p0, pairsh(p0)), p1= vplus<P>(p1, pairsh(p1));
  p0= vmuls<P>(p0, h2v), p1= vmuls<P>(p1, h2v);
  const __m128i r0= pack4(p0), r1= pack4(p1);
  vstore<P>(o + (t >> 1), vcombine128<P>(r0, r1));
 }
 for (int j= t >> 1; j < half; ++j) {  // 端数 (Lc は 128 以上なので普通は通らない)
  const int p= ADJ ? 2 * j : (((j>> 1)<< 2) | (j & 1));
  const int q= p ^ (ADJ ? 1 : 2);
  u32 x= smul<P>(smul<P>(A[p], mc<P>::r2), B[q]);
  if (!square) {
   x= slow<P>(x + smul<P>(smul<P>(A[q], mc<P>::r2), B[p]));
   x= smul<P>(x, smont<P>(u32((P + 1) / 2)));
  }
  if (M) x= smul<P>(smont<P>(x), M[p]);
  o[j]= smont<P>(x);
 }
}
#endif

// A(x) B(-x) の偶数次の部分の係数を out[0..Lc/2) に書く。A、B は長さ Lc の変換 (ふつうの表現)。
// A == B のときは平方として扱う (積を 1 つ省く)。mult を渡すと、位置 p の項に mult[p] を掛ける
// (合成の逆の、巡回の x^{-1} 倍)。
template <unsigned P> static void even_idft_product(ZMod<P>* out, const ZMod<P>* a, const ZMod<P>* b, int Lc, const ZMod<P>* mult= nullptr, int prune_bit= -1) {
 const int half= Lc >> 1;
 if (half <= 1) {
  out[0]= a[0] * b[0];
  return;
 }
#if defined(NEO_BP2_SIMD)
 using namespace neo_ntt_avx2_internal;
 unsigned* o= reinterpret_cast<unsigned*>(out);
 const unsigned* A= reinterpret_cast<const unsigned*>(a);
 const unsigned* B= reinterpret_cast<const unsigned*>(b);
 const unsigned* M= reinterpret_cast<const unsigned*>(mult);
 const bool square= (a == b);
 if ((__builtin_ctz(unsigned(Lc)) & 1) != 0) even_product_vec<P, true>(o, A, B, M, Lc, square);
 else even_product_vec<P, false>(o, A, B, M, Lc, square);
 idft_mont_bit_clear<P>(o, half, prune_bit);
#else
 const bool adj= (__builtin_ctz(unsigned(Lc)) & 1) != 0;
 const ZMod<P> iv2= ZMod<P>(2).inv();
 std::vector<ZMod<P>> v(half);
 for (int j= 0; j < half; ++j) {
  const int p= adj ? 2 * j : (((j>> 1)<< 2) | (j & 1));
  const int q= p ^ (adj ? 1 : 2);
  ZMod<P> x= a[p] * b[q] + a[q] * b[p];
  if (mult) x*= mult[p] * mult[q];
  v[j]= x * iv2;
 }
 if (prune_bit >= 0) neo_bp2::idft_bit_clear<unsigned(P)>(v.data(), half, prune_bit);
 else Ntt::idft(v.data(), half);
 for (int j= 0; j < half; ++j) out[j]= v[j];
#endif
}
}  // namespace neo_bp2

#if defined(NEO_BP2_PUSHED)
#pragma GCC pop_options
#undef NEO_BP2_PUSHED
#endif
