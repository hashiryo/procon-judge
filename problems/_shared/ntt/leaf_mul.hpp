#pragma once
// NeoLibrary の AVX2 の核の、葉の積 (leaf_mul) の書き比べ。葉は x^8 - w で割った余りで、a を 1 つずつ回した 8 本の列 (はみ出す分には w を掛ける) に b の係数を掛けて足す。
// 今の核は、窓 [w a | a] を 1 つ先の葉の分だけメモリに作って、ずらして読む。x86 は、2 回に分けて書いた所をまたいで読むと、書き込みがキャッシュに届くまで待つ。
//   leaf_mul_block: 窓を AHEAD 個先まで、まとめて作っておく。
//   leaf_mul_align: 窓をメモリに置かず、並べ替えの命令 (vperm2i128 1 つと vpalignr 6 つ) で作る。
#include <algorithm>
#include "neo/base/core/convolve/ntt.hpp"

namespace leaf_mul_exp {
using namespace neo_ntt_avx2_internal;
// e と o (偶数レーンと奇数レーンの 64 bit の和) を R で割り、c を掛けて書く。
template <unsigned P, bool add> void finish(u32* dst, V e, V o, const factor& c) {
 const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
 e= _mm256_add_epi64(e, _mm256_mul_epu32(_mm256_mul_epu32(e, niv), pv)), o= _mm256_add_epi64(o, _mm256_mul_epu32(_mm256_mul_epu32(o, niv), pv));
 V r= vscale<P>(_mm256_blend_epi32(_mm256_srli_epi64(e, 32), o, 0xAA), c);
 if constexpr (add) r= vlow<P>(vplus<P>(vload<P>(dst), r));
 vstore<P>(dst, r);
}
template <unsigned P, bool add, int AHEAD= 8> void leaf_mul_block(u32* dst, const u32* a, const u32* b, int m, int first, int count) {
 const u32* lw= leaf_table<P>(m);
 const factor c= splat<P>(product_scale<P>(m));
 alignas(64) u32 win[2][AHEAD][16], ys[2][AHEAD][8];
 const int end= first + count;
 const auto build= [&](int s, int side) {
  for (int i= s, t= 0; i < std::min(end, s + AHEAD); ++i, ++t) {
   const V x= vcanon<P>(vload<P>(a + 8 * i));
   vstore<P>(win[side][t], vscale<P>(x, splat<P>(lw[i], lw[m + i]))), vstore<P>(win[side][t] + 8, x), vstore<P>(ys[side][t], vcanon<P>(vload<P>(b + 8 * i)));
  }
 };
 build(first, 0);
 for (int s= first, side= 0; s < end; s+= AHEAD, side^= 1) {
  build(s + AHEAD, side ^ 1);
  for (int i= s, t= 0; i < std::min(end, s + AHEAD); ++i, ++t) {
   const u32 *x= win[side][t] + 8, *y= ys[side][t];
   V prev= vload<P>(x), yj= vsplat<P>(y[0]);
   V e= _mm256_mul_epu32(prev, yj), o= _mm256_mul_epu32(_mm256_srli_epi64(prev, 32), yj);
#pragma GCC unroll 8
   for (int j= 1; j < 8; ++j) {
    const V cur= vload<P>(x - j);
    yj= vsplat<P>(y[j]);
    e= _mm256_add_epi64(e, _mm256_mul_epu32(cur, yj)), o= _mm256_add_epi64(o, _mm256_mul_epu32(prev, yj));
    prev= cur;
   }
   finish<P, add>(dst + 8 * i, e, o, c);
  }
 }
}
template <unsigned P, bool add> void leaf_mul_align(u32* dst, const u32* a, const u32* b, int m, int first, int count) {
 const u32* lw= leaf_table<P>(m);
 const factor c= splat<P>(product_scale<P>(m));
 for (int i= first; i < first + count; ++i) {
  const V x= vcanon<P>(vload<P>(a + 8 * i)), wx= vscale<P>(x, splat<P>(lw[i], lw[m + i])), mid= _mm256_permute2x128_si256(wx, x, 0x21);
  // s[j] は、列 [w a | a] の 8 - j 番目から 8 個。
  const V s[8]= {x, _mm256_alignr_epi8(x, mid, 12), _mm256_alignr_epi8(x, mid, 8), _mm256_alignr_epi8(x, mid, 4), mid, _mm256_alignr_epi8(mid, wx, 12), _mm256_alignr_epi8(mid, wx, 8), _mm256_alignr_epi8(mid, wx, 4)};
  alignas(32) u32 y[8];
  vstore<P>(y, vcanon<P>(vload<P>(b + 8 * i)));
  V yj= vsplat<P>(y[0]), e= _mm256_mul_epu32(x, yj), o= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), yj);
#pragma GCC unroll 8
  for (int j= 1; j < 8; ++j) yj= vsplat<P>(y[j]), e= _mm256_add_epi64(e, _mm256_mul_epu32(s[j], yj)), o= _mm256_add_epi64(o, _mm256_mul_epu32(s[j - 1], yj));
  finish<P, add>(dst + 8 * i, e, o, c);
 }
}
// 長さ l の積だけ (op 0 は今の核、1 は block、2 は align) か、積と逆変換 (op 3 は今の核、4 は block、5 は align) を times 回。
template <int op> void repeat_op(int l, int times) {
 constexpr unsigned P= 998244353;
 using Z= ZMod<P>;
 static std::vector<Z, alloc_internal::AllocNoInit<Z>> a(l), b(l);
 static const bool ready= [&] {
  for (int i= 0; i < l; ++i) a[i]= Z(i + 1), b[i]= Z(2 * i + 1);
  return true;
 }();
 u32 *x= reinterpret_cast<u32*>(a.data()), *y= reinterpret_cast<u32*>(b.data());
 const auto leaf= [&](int i, int count) {
  if constexpr (op % 3 == 0) leaf_mul<P, false>(x, x, y, l / 8, i, count);
  if constexpr (op % 3 == 1) leaf_mul_block<P, false>(x, x, y, l / 8, i, count);
  if constexpr (op % 3 == 2) leaf_mul_align<P, false>(x, x, y, l / 8, i, count);
 };
 for (int t= 0; ready && t < times; ++t)
  if constexpr (op < 3) leaf(0, l / 8);
  else walk<P, false, true>(x, nullptr, l / 8, 0, 0, leaf);
}
}  // namespace leaf_mul_exp
