#pragma once
// 試作: NeoLibrary の NTT の核に足す 2 つの口 (procon-judge の _shared に置く仮の実装)。
//  口 1 (まとめる): 同じ長さ n の k 本の列を、ひねりの表の読み込みを共有してまとめて変換する。
//  口 2 (pruned): 入力の上の部分が 0 の順変換 (dft_pruned) と、出力の前半 (後半) だけが要る逆変換 (idft_half)。
// 並びと値の表現は核の dft / idft とそのまま同じ (4 進の桁の逆、入口で Montgomery、出口で戻す)。
// 実装は neo/base/core/convolve/ntt_avx2_impl.hpp の段の関数と同じ形で、AVX2 か SIMDe が要る。
// どちらも無いときは 1 本ずつ Ntt::dft / Ntt::idft に回す (正しいが速くない)。
//
// pruned の順変換の前提: n は 2 の冪、len_in <= n、L は n/2 以下の 2 の冪で、
//   a[i] = 0 (i >= len_in)、a[y * 2L + x] = 0 (x >= L)。どちらも破っても答えは正しい (0 を 0 として回すだけ) が、
// 破ると速くならない。L は行の半分の長さで、行が 2L おきに並ぶ形の 0 を見る (Kronecker 置換の並び)。
// idft_half は出力の [0, n/2) (upper = false) か [n/2, n) (upper = true) だけを書き、その半分に 1/n を掛ける。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"

#if !defined(NEO_NTT_SCALAR) && (defined(__AVX2__) || defined(SIMDE_ENABLE_NATIVE_ALIASES))
#define NEO_BP_SIMD 1
#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#define NEO_BP_PUSHED 1
#endif

namespace neo_bp {
#if defined(NEO_BP_SIMD)
namespace det {
using namespace neo_ntt_avx2_internal;

// まとめる順変換の 1 段 (len の段、h = len/4 が 8 以上)。ひねりの読み込みを k 本で共有する。
template <unsigned P> void dft_stage_cols(u32* const* d, int n, int len, int k) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, false);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& im= im_vec<P>();
 const V imw= vsplat<P>(im_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  for (int jv= 0; jv < hv; ++jv) {
   const int j= jv << 3;
   const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
   const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
   for (int c= 0; c < k; ++c) {
    u32* p= d[c] + b + j;
    const V u0= vload<P>(p), u1= vload<P>(p + h), u2= vload<P>(p + 2 * h), u3= vload<P>(p + 3 * h);
    const V t0= vplus<P>(u0, u2), t2v= vplus<P>(u1, u3);
    const V t1v= vdiff<P>(u0, u2), t3v= vdiff<P>(u1, u3);
    const V l0= vlow<P>(t0), l1= vlow<P>(t1v), l2= vlow<P>(t2v);
    const V pi= vmults<P>(t3v, im, imw);
    const V s1= vplus<P>(l1, pi), s3= vdiff<P>(l1, pi);
    vstore<P>(p, vlow<P>(vplus<P>(l0, l2)));
    vstore<P>(p + h, vmult<P>(s1, w1, g1));
    vstore<P>(p + 2 * h, vmult<P>(vdiff<P>(l0, l2), w2, g2));
    vstore<P>(p + 3 * h, vmult<P>(s3, w3, g3));
   }
  }
 }
}

// まとめる逆変換の 1 段。
template <unsigned P> void idft_stage_cols(u32* const* d, int n, int len, int k) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, true);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& ii= ii_vec<P>();
 const V imw= vsplat<P>(ii_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  for (int jv= 0; jv < hv; ++jv) {
   const int j= jv << 3;
   const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
   const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
   for (int c= 0; c < k; ++c) {
    u32* p= d[c] + b + j;
    const V u0= vload<P>(p);
    const V y1= vmult<P>(vload<P>(p + h), w1, g1);
    const V y2= vmult<P>(vload<P>(p + 2 * h), w2, g2);
    const V y3= vmult<P>(vload<P>(p + 3 * h), w3, g3);
    const V t0= vlow<P>(vplus<P>(u0, y2)), t2v= vlow<P>(vdiff<P>(u0, y2));
    const V t1v= vlow<P>(vplus<P>(y1, y3)), t3v= vmults<P>(vdiff<P>(y1, y3), ii, imw);
    vstore<P>(p, vlow<P>(vplus<P>(t0, t1v)));
    vstore<P>(p + h, vlow<P>(vplus<P>(t2v, t3v)));
    vstore<P>(p + 2 * h, vlow<P>(vdiff<P>(t0, t1v)));
    vstore<P>(p + 3 * h, vlow<P>(vdiff<P>(t2v, t3v)));
   }
  }
 }
}

// 0 の列 (bit l が立った 8 個) を書き込む。
template <unsigned P> void store_zeros4(u32* p, int h) {
 const V z= _mm256_setzero_si256();
 vstore<P>(p, z), vstore<P>(p + h, z), vstore<P>(p + 2 * h, z), vstore<P>(p + 3 * h, z);
}

// pruned の順変換の 1 段 (len の段)。h > L で、bit l (L = 2^l) が立った j の蝶は 0 を書いて飛ばす。
// 入力の 0 は前提で入っているので、飛ばさなくても答えは同じ。
template <unsigned P> void dft_stage_pruned(u32* d, int n, int len, int L) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, false);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& im= im_vec<P>();
 const V imw= vsplat<P>(im_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  for (int jv= 0; jv < hv; ++jv) {
   const int j= jv << 3;
   u32* p= d + b + j;
   if (j & L) {
    store_zeros4<P>(p, h);
    continue;
   }
   const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
   const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
   const V u0= vload<P>(p), u1= vload<P>(p + h), u2= vload<P>(p + 2 * h), u3= vload<P>(p + 3 * h);
   const V t0= vplus<P>(u0, u2), t2v= vplus<P>(u1, u3);
   const V t1v= vdiff<P>(u0, u2), t3v= vdiff<P>(u1, u3);
   const V l0= vlow<P>(t0), l1= vlow<P>(t1v), l2= vlow<P>(t2v);
   const V pi= vmults<P>(t3v, im, imw);
   const V s1= vplus<P>(l1, pi), s3= vdiff<P>(l1, pi);
   vstore<P>(p, vlow<P>(vplus<P>(l0, l2)));
   vstore<P>(p + h, vmult<P>(s1, w1, g1));
   vstore<P>(p + 2 * h, vmult<P>(vdiff<P>(l0, l2), w2, g2));
   vstore<P>(p + 3 * h, vmult<P>(s3, w3, g3));
  }
 }
}

// pruned の順変換の 1 段を k 本まとめて。
template <unsigned P> void dft_stage_cols_pruned(u32* const* d, int n, int len, int L, int k) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, false);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& im= im_vec<P>();
 const V imw= vsplat<P>(im_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  for (int jv= 0; jv < hv; ++jv) {
   const int j= jv << 3;
   const bool zero= (j & L) != 0;
   V w1, w2, w3, g1, g2, g3;
   if (!zero) {
    w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
    g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
   }
   for (int c= 0; c < k; ++c) {
    u32* p= d[c] + b + j;
    if (zero) {
     store_zeros4<P>(p, h);
     continue;
    }
    const V u0= vload<P>(p), u1= vload<P>(p + h), u2= vload<P>(p + 2 * h), u3= vload<P>(p + 3 * h);
    const V t0= vplus<P>(u0, u2), t2v= vplus<P>(u1, u3);
    const V t1v= vdiff<P>(u0, u2), t3v= vdiff<P>(u1, u3);
    const V l0= vlow<P>(t0), l1= vlow<P>(t1v), l2= vlow<P>(t2v);
    const V pi= vmults<P>(t3v, im, imw);
    const V s1= vplus<P>(l1, pi), s3= vdiff<P>(l1, pi);
    vstore<P>(p, vlow<P>(vplus<P>(l0, l2)));
    vstore<P>(p + h, vmult<P>(s1, w1, g1));
    vstore<P>(p + 2 * h, vmult<P>(vdiff<P>(l0, l2), w2, g2));
    vstore<P>(p + 3 * h, vmult<P>(s3, w3, g3));
   }
  }
 }
}

// 一番上の段 (len = n) の pruned の順変換。0 の列 (bit l) と、index >= len_in の 0 の両方を見る。
template <unsigned P> void dft_stage_top_pruned(u32* d, int n, int len_in, int L) {
 const int h= n>> 2, hv= h>> 3;
 const u32* tab= build_tw<P>(n, h, false);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& im= im_vec<P>();
 const V imw= vsplat<P>(im_scalar<P>() * mc<P>::ni);
 const bool strided= h > L;
 for (int jv= 0; jv < hv; ++jv) {
  const int j= jv << 3;
  u32* p= d + j;
  if (strided && (j & L)) {
   store_zeros4<P>(p, h);
   continue;
  }
  const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
  const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
  const V u0= vload<P>(p);
  if (j + 2 * h >= len_in) {
   // 上の半分 (u2, u3) は 0。t0 = u0、t1 = u0、t2 = u1、t3 = u1 の蝶。
   const V u1= vload<P>(p + h);
   const V pi= vmults<P>(u1, im, imw);
   const V s1= vplus<P>(u0, pi), s3= vdiff<P>(u0, pi);
   vstore<P>(p, vlow<P>(vplus<P>(u0, u1)));
   vstore<P>(p + h, vmult<P>(s1, w1, g1));
   vstore<P>(p + 2 * h, vmult<P>(vdiff<P>(u0, u1), w2, g2));
   vstore<P>(p + 3 * h, vmult<P>(s3, w3, g3));
   continue;
  }
  const V u1= vload<P>(p + h), u2= vload<P>(p + 2 * h);
  const V u3= (j + 3 * h < len_in) ? vload<P>(p + 3 * h) : _mm256_setzero_si256();
  const V t0= vplus<P>(u0, u2), t2v= vplus<P>(u1, u3);
  const V t1v= vdiff<P>(u0, u2), t3v= vdiff<P>(u1, u3);
  const V l0= vlow<P>(t0), l1= vlow<P>(t1v), l2= vlow<P>(t2v);
  const V pi= vmults<P>(t3v, im, imw);
  const V s1= vplus<P>(l1, pi), s3= vdiff<P>(l1, pi);
  vstore<P>(p, vlow<P>(vplus<P>(l0, l2)));
  vstore<P>(p + h, vmult<P>(s1, w1, g1));
  vstore<P>(p + 2 * h, vmult<P>(vdiff<P>(l0, l2), w2, g2));
  vstore<P>(p + 3 * h, vmult<P>(s3, w3, g3));
 }
}

// 逆変換の一番上の段 (len = n) で、前半 (upper = false) か後半 (upper = true) だけを書く。
template <unsigned P> void idft_stage_top_half(u32* d, int n, bool upper) {
 const int h= n>> 2, hv= h>> 3;
 const u32* tab= build_tw<P>(n, h, true);
 const u32 *t1= tab, *t2= tab + h, *t3= tab + 2 * h;
 const u32 *u1w= tab + 3 * h, *u2w= u1w + h, *u3w= u2w + h;
 const V& ii= ii_vec<P>();
 const V imw= vsplat<P>(ii_scalar<P>() * mc<P>::ni);
 for (int jv= 0; jv < hv; ++jv) {
  const int j= jv << 3;
  u32* p= d + j;
  const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
  const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
  const V u0= vload<P>(p);
  const V y1= vmult<P>(vload<P>(p + h), w1, g1);
  const V y2= vmult<P>(vload<P>(p + 2 * h), w2, g2);
  const V y3= vmult<P>(vload<P>(p + 3 * h), w3, g3);
  const V t0= vlow<P>(vplus<P>(u0, y2)), t2v= vlow<P>(vdiff<P>(u0, y2));
  const V t1v= vlow<P>(vplus<P>(y1, y3)), t3v= vmults<P>(vdiff<P>(y1, y3), ii, imw);
  if (!upper) {
   vstore<P>(p, vlow<P>(vplus<P>(t0, t1v)));
   vstore<P>(p + h, vlow<P>(vplus<P>(t2v, t3v)));
  } else {
   vstore<P>(p + 2 * h, vlow<P>(vdiff<P>(t0, t1v)));
   vstore<P>(p + 3 * h, vlow<P>(vdiff<P>(t2v, t3v)));
  }
 }
}
}  // namespace det
#endif

// まとめる積の作業の配列。長さごとに残す。
template <unsigned P> struct multi_work {
 static inline thread_local std::vector<ZMod<P>> fa;
 static inline thread_local std::vector<std::vector<ZMod<P>>> fb;
 static void reserve(int l, int k) {
  if (int(fa.size()) < l) fa.assign(l, ZMod<P>());
  if (int(fb.size()) < k) fb.resize(k);
  for (int c= 0; c < k; ++c)
   if (int(fb[c].size()) < l) fb[c].assign(l, ZMod<P>());
 }
};

// 試作の口。並びは核の dft / idft と同じ。
// 係数の型 K から法を取り出す (口が ZMod の法をテンプレート引数に取るため)。
template <class K> struct mod_of;
template <unsigned P> struct mod_of<ZMod<P>> {
 static constexpr unsigned value= P;
};

struct Bp {
 // k 本の列 (p[c] が長さ n) をまとめて順変換する。
 template <unsigned P> static void dft_batch(ZMod<P>* const* p, int n, int k) {
#if defined(NEO_BP_SIMD)
  if (n <= 1) return;
  assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
  std::vector<unsigned*> d(k);
  for (int c= 0; c < k; ++c) d[c]= reinterpret_cast<unsigned*>(p[c]);
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::to_mont<P>(d[c], n);
  int tile= n;
  while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
  for (int len= n; len > tile; len>>= 2) det::dft_stage_cols<P>(d.data(), n, len, k);
  for (int b= 0; b < n; b+= tile)
   for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::dft_stages_small<P>(d[c] + b, tile);
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::from_mont<P>(d[c], n);
#else
  for (int c= 0; c < k; ++c) Ntt::dft(p[c], n);
#endif
 }

 template <unsigned P> static void idft_batch(ZMod<P>* const* p, int n, int k) {
#if defined(NEO_BP_SIMD)
  if (n <= 1) return;
  assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
  std::vector<unsigned*> d(k);
  for (int c= 0; c < k; ++c) d[c]= reinterpret_cast<unsigned*>(p[c]);
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::to_mont<P>(d[c], n);
  int tile= n;
  while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
  for (int b= 0; b < n; b+= tile)
   for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::idft_stages_small<P>(d[c] + b, tile);
  for (int len= tile<< 2; len <= n; len<<= 2) det::idft_stage_cols<P>(d.data(), n, len, k);
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::scale_by<P>(d[c], n, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
#else
  for (int c= 0; c < k; ++c) Ntt::idft(p[c], n);
#endif
 }

 template <unsigned P> static void even_dft_batch(ZMod<P>* const* p, int n, int k) {
  for (int c= 0; c < k; ++c) Ntt::even_dft(p[c], n);
 }

 // 入力の上側が 0 の順変換。a[i] = 0 (i >= len_in)、a[y * 2L + x] = 0 (x >= L)。
 template <unsigned P> static void dft_pruned(ZMod<P>* a, int n, int len_in, int L) {
#if defined(NEO_BP_SIMD)
  if (n <= 1) return;
  assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
  unsigned* d= reinterpret_cast<unsigned*>(a);
  neo_ntt_avx2_internal::to_mont<P>(d, n);
  int tile= n;
  while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
  if (n > tile) {
   det::dft_stage_top_pruned<P>(d, n, len_in, L);
   for (int len= n>> 2; len > tile; len>>= 2) {
    if ((len >> 2) > L && L >= 8) det::dft_stage_pruned<P>(d, n, len, L);
    else neo_ntt_avx2_internal::dft_stage_vec<P>(d, n, len);
   }
   for (int b= 0; b < n; b+= tile) neo_ntt_avx2_internal::dft_stages_small<P>(d + b, tile);
  } else {
   neo_ntt_avx2_internal::dft_stages_small<P>(d, n);
  }
  neo_ntt_avx2_internal::from_mont<P>(d, n);
#else
  Ntt::dft(a, n);
#endif
 }

 // k 本の列を、同じ前提でまとめて pruned の順変換。
 template <unsigned P> static void dft_pruned_batch(ZMod<P>* const* p, int n, int len_in, int L, int k) {
#if defined(NEO_BP_SIMD)
  if (n <= 1) return;
  assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
  std::vector<unsigned*> d(k);
  for (int c= 0; c < k; ++c) d[c]= reinterpret_cast<unsigned*>(p[c]);
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::to_mont<P>(d[c], n);
  int tile= n;
  while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
  if (n > tile) {
   det::dft_stage_top_pruned<P>(d[0], n, len_in, L);
   for (int c= 1; c < k; ++c) det::dft_stage_top_pruned<P>(d[c], n, len_in, L);
   for (int len= n>> 2; len > tile; len>>= 2) {
    if ((len >> 2) > L && L >= 8) det::dft_stage_cols_pruned<P>(d.data(), n, len, L, k);
    else det::dft_stage_cols<P>(d.data(), n, len, k);
   }
   for (int b= 0; b < n; b+= tile)
    for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::dft_stages_small<P>(d[c] + b, tile);
  } else {
   for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::dft_stages_small<P>(d[c], n);
  }
  for (int c= 0; c < k; ++c) neo_ntt_avx2_internal::from_mont<P>(d[c], n);
#else
  for (int c= 0; c < k; ++c) Ntt::dft(p[c], n);
#endif
 }

 // 逆変換で、前半 (upper = false) か後半 (upper = true) だけを書く。
 template <unsigned P> static void idft_half(ZMod<P>* a, int n, bool upper) {
#if defined(NEO_BP_SIMD)
  if (n <= 1) return;
  assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
  unsigned* d= reinterpret_cast<unsigned*>(a);
  neo_ntt_avx2_internal::to_mont<P>(d, n);
  int tile= n;
  while (tile > neo_ntt_avx2_internal::dft_tile) tile>>= 2;
  if (n > tile) {
   for (int b= 0; b < n; b+= tile) neo_ntt_avx2_internal::idft_stages_small<P>(d + b, tile);
   for (int len= tile<< 2; len < n; len<<= 2) neo_ntt_avx2_internal::idft_stage_vec<P>(d, n, len);
   det::idft_stage_top_half<P>(d, n, upper);
   const unsigned c= neo_ntt_avx2_internal::inv_n_scalar<P>(n);
   if (upper) neo_ntt_avx2_internal::scale_by<P>(d + n / 2, n / 2, c);
   else neo_ntt_avx2_internal::scale_by<P>(d, n / 2, c);
  } else {
   neo_ntt_avx2_internal::idft_stages<P>(d, n);
   neo_ntt_avx2_internal::scale_by<P>(d, n, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
  }
#else
  Ntt::idft(a, n);
#endif
 }

 // 口 1 の使い方の 1 つ: 1 本の a と k 本の b[c] の積を、a の変換を 1 回だけ回して作る。
 // out[c][t - lo[c]] = Σ a[i] b[c][j] (i + j = t, lo[c] <= t < hi[c])。n >= 1、m[c] >= 1。
 template <unsigned P>
 static void convolve_range_multi(const ZMod<P>* a, int n, const ZMod<P>* const* b, const int* m, const int* lo, const int* hi, int k,
                                  ZMod<P>* const* out) {
  int l= 1;
  for (int c= 0; c < k; ++c) {
   const int need= std::max(hi[c], n + m[c] - 1 - lo[c]);
   while (l < need) l<<= 1;
  }
  multi_work<P>::reserve(l, k);
  ZMod<P>* fa= multi_work<P>::fa.data();
  std::copy(a, a + n, fa), std::fill(fa + n, fa + l, ZMod<P>());
  const int half_l= l >> 1;
  if (n <= half_l) dft_pruned<P>(fa, l, n, half_l);
  else Ntt::dft(fa, l);
  for (int c= 0; c < k; ++c) {
   ZMod<P>* p= multi_work<P>::fb[c].data();
   std::copy(b[c], b[c] + m[c], p), std::fill(p + m[c], p + l, ZMod<P>());
   if (m[c] <= half_l) dft_pruned<P>(p, l, m[c], half_l);
   else Ntt::dft(p, l);
   for (int i= 0; i < l; ++i) p[i]*= fa[i];
   if (lo[c] >= half_l) idft_half<P>(p, l, true);
   else Ntt::idft(p, l);
   for (int t= lo[c]; t < hi[c]; ++t) out[c][t - lo[c]]= p[t];
  }
 }
};

}  // namespace neo_bp

#if defined(NEO_BP_PUSHED)
#pragma GCC pop_options
#undef NEO_BP_PUSHED
#endif
