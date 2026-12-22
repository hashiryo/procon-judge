#pragma once
// 試作：NeoLibrary の ntt_avx2_impl.hpp の写しに、葉の Graeffe の積 (graeffe、graeffe_up)、空きの列を飛ばす段 (pad)、
// 葉の中の長さ 8 の DFT (leaf_dft) と、それを使う口 (名前の末尾が _raw、_new のもの) を足した。
// AVX2 の実装 (procon-judge の self/ntt の 3 本目と 5 本目)。核のヘッダ (ntt_simd.hpp) が読む。
// x86 では intrinsics、それ以外は SIMDe で、同じソースが通る。小道具 (mc、smul、vmul、vmults など) は
// ntt_avx2_tools.hpp にある。
// 値は Montgomery (R = 2^32) で持ち、dft の入口で直して idft の出口で戻す (dft と idft の入出力はふつうの表現)。
// dft は DIF で、評価点は 4 進の桁を逆にした順。idft は DIT。どちらも長さ nv の配列をベクトル (8 個の係数) で回す。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/naive.hpp"
#include "neo/base/core/convolve/ntt_avx2_tools.hpp"

// GCC の -O2 は段の内側の組み方が甘く、O3 と unroll-loops で self-ntt-convolution が 8% ほど速い
// (procon-judge の核の 12 本目で測った)。clang はこの pragma を知らないので、そのまま -O2 で組まれる。
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#define NEO_NTT_AVX2_PUSHED 1
#endif

namespace neo_ntt_avx2_internal {

// 段のひねりの表。長さ len の段では h = len/4 として、tw[j] = ω_len^j、tw[h + j] = ω_len^{2j}、tw[2h + j] = ω_len^{3j}。
// 前半 3h が w (Montgomery)、後半 3h が wi = w * ni mod 2^32 (商を vpmulld で作るため)。
// 長さと向きごとに 1 回だけ作って残す (小さい n を何度も変換するときの作り直しを避ける)。
template <unsigned P> struct scratch {
 static inline thread_local u32* tw[2][26]= {};
};
// inv = false で順変換 (ω_len^j)、true で逆変換 (ω_len^{-j})。
template <unsigned P> const u32* build_tw(int len, int h, bool inv) {
 u32*& tab= scratch<P>::tw[inv ? 1 : 0][__builtin_ctz(unsigned(len))];
 if (tab) return tab;
 tab= table_alloc(6 * h);
 const u32 g= groot<P>();
 const u32 wl= smont<P>(spow<P>(g, inv ? u64(P - 1) - u64(P - 1) / unsigned(len) : u64(P - 1) / unsigned(len)));
 const u32 c2= smul<P>(wl, wl), c3= smul<P>(c2, wl);
 u32 a1[8], a2[8], a3[8];
 a1[0]= a2[0]= a3[0]= mc<P>::r;
 for (int j= 1; j < 8; ++j) a1[j]= smul<P>(a1[j - 1], wl), a2[j]= smul<P>(a2[j - 1], c2), a3[j]= smul<P>(a3[j - 1], c3);
 V w1= vload<P>(a1), w2= vload<P>(a2), w3= vload<P>(a3);
 const V r1= vsplat<P>(smul<P>(a1[7], wl));
 const V r2= vsplat<P>(smul<P>(a2[7], c2));
 const V r3= vsplat<P>(smul<P>(a3[7], c3));
 u32* p1= tab;
 u32* p2= p1 + h;
 u32* p3= p2 + h;
 // 表の値は P 未満に正規化する。vmuls の結果は 2P 未満なので、そのまま入れると
 // 段の掛け算の前提 (w < P) が崩れ、遅延還元の値が 2P を超えて 2^32 の桁あふれを起こす。
 for (int j= 0; j < h; j+= 8) {
  vstore<P>(p1 + j, w1), vstore<P>(p2 + j, w2), vstore<P>(p3 + j, w3);
  w1= vcanon<P>(vmuls<P>(w1, r1)), w2= vcanon<P>(vmuls<P>(w2, r2)), w3= vcanon<P>(vmuls<P>(w3, r3));
 }
 u32* q1= tab + 3 * h;
 u32* q2= q1 + h;
 u32* q3= q2 + h;
 const u32 niv= mc<P>::ni;
 for (int j= 0; j < h; ++j) q1[j]= u32(p1[j] * niv), q2[j]= u32(p2[j] * niv), q3[j]= u32(p3[j] * niv);
 return tab;
}

// 順変換の 1 段 (len の段、h = len/4 が 8 以上)。
template <unsigned P> void dft_stage_vec(u32* d, int n, int len) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, false);
 const u32* t1= tab;
 const u32* t2= tab + h;
 const u32* t3= tab + 2 * h;
 const u32* u1w= tab + 3 * h;
 const u32* u2w= u1w + h;
 const u32* u3w= u2w + h;
 const V& im= im_vec<P>();
 const V imw= vsplat<P>(im_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  u32* q= d + b;
  for (int jv= 0; jv < hv; ++jv) {
   u32* p= q + (jv << 3);
   const int j= jv << 3;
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

// 逆変換の 1 段 (len の段、h = len/4 が 8 以上)。
template <unsigned P> void idft_stage_vec(u32* d, int n, int len) {
 const int h= len>> 2, hv= len>> 5;
 const u32* tab= build_tw<P>(len, h, true);
 const u32* t1= tab;
 const u32* t2= tab + h;
 const u32* t3= tab + 2 * h;
 const u32* u1w= tab + 3 * h;
 const u32* u2w= u1w + h;
 const u32* u3w= u2w + h;
 const V& ii= ii_vec<P>();
 const V imw= vsplat<P>(ii_scalar<P>() * mc<P>::ni);
 for (int b= 0; b < n; b+= len) {
  u32* q= d + b;
  for (int jv= 0; jv < hv; ++jv) {
   u32* p= q + (jv << 3);
   const int j= jv << 3;
   const V w1= vload<P>(t1 + j), w2= vload<P>(t2 + j), w3= vload<P>(t3 + j);
   const V g1= vload<P>(u1w + j), g2= vload<P>(u2w + j), g3= vload<P>(u3w + j);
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

// 最後の基数 2 の段 (h = 1)。8 個 (4 対) ずつ。順変換にも逆変換にも使える (1/2 は掛けない)。
template <unsigned P> void dft_stage_r2(u32* d, int n) {
 int i= 0;
 for (; i + 8 <= n; i+= 8) {
  const V v= vload<P>(d + i);
  const V w= _mm256_shuffle_epi32(v, _MM_SHUFFLE(2, 3, 0, 1));  // [a1,a0,a3,a2]
  const V s= vlow<P>(vplus<P>(v, w));                          // 偶数レーン: a+b
  const V t= vlow<P>(vdiff<P>(w, v));                          // 奇数レーン: a-b
  vstore<P>(d + i, _mm256_blend_epi32(s, t, 0xAA));
 }
 for (; i < n; i+= 2) {
  const u32 u= d[i], v= d[i + 1];
  d[i]= slow<P>(u + v), d[i + 1]= slow<P>(sdiff<P>(u, v));
 }
}

// len = 4 の段 (h = 1)。2 ブロック (8 個) ずつ。128 bit レーンの中の 4 個で DFT4 をする。
// s = [u0+u2, u1+u3]、dd = [u0-u2, u1-u3] として、out0 = s0+s1、out2 = s0-s1、out1 = dd0+i dd1、out3 = dd0-i dd1 (ひねりは 1)。
// 値はレーン 0 か全レーンにできるので、最後にレーン 0〜3 へ並べ直す。順変換。
template <unsigned P> void dft_stage_h1(u32* d, int n) {
 const V& im= im_vec<P>();
 for (int b= 0; b < n; b+= 8) {
  const V v= vload<P>(d + b);
  const V sw= _mm256_shuffle_epi32(v, _MM_SHUFFLE(1, 0, 3, 2));  // [e2,e3,e0,e1]
  const V s= vlow<P>(vplus<P>(v, sw));                          // [t0,t1,t0,t1] (t0 = e0+e2、t1 = e1+e3)
  const V dd= vlow<P>(vdiff<P>(v, sw));                         // [t2,t3,-t2,-t3] (t2 = e0-e2、t3 = e1-e3)
  const V p= _mm256_shuffle_epi32(s, _MM_SHUFFLE(2, 3, 0, 1));   // [t1,t0,t1,t0]
  const V q= _mm256_shuffle_epi32(dd, _MM_SHUFFLE(2, 3, 0, 1));  // [t3,t2,t3,t2]
  const V iq= vmuls<P>(q, im);                                  // [i t3, i t2, ..]
  const V a0= vlow<P>(vplus<P>(s, p));                          // 全レーン out0 = t0+t1
  const V a1= _mm256_shuffle_epi32(vlow<P>(vplus<P>(dd, iq)), _MM_SHUFFLE(0, 0, 0, 0));   // out1 = t2+i t3
  const V a2= _mm256_shuffle_epi32(vlow<P>(vdiff<P>(s, p)), _MM_SHUFFLE(0, 0, 0, 0));      // out2 = t0-t1
  const V a3= _mm256_shuffle_epi32(vlow<P>(vdiff<P>(dd, iq)), _MM_SHUFFLE(0, 0, 0, 0));    // out3 = t2-i t3
  vstore<P>(d + b, _mm256_blend_epi32(_mm256_blend_epi32(a0, a1, 0x22), _mm256_blend_epi32(a2, a3, 0x88), 0xCC));
 }
}

// len = 4 の段 (h = 1)。逆変換。
template <unsigned P> void idft_stage_h1(u32* d, int n) {
 const V& ii= ii_vec<P>();
 for (int b= 0; b < n; b+= 8) {
  const V v= vload<P>(d + b);
  const V sw= _mm256_shuffle_epi32(v, _MM_SHUFFLE(1, 0, 3, 2));  // [e2,e3,e0,e1]
  const V s= vlow<P>(vplus<P>(v, sw));                          // [t0,t1,t0,t1]
  const V dd= vlow<P>(vdiff<P>(v, sw));                         // [t2,t3,-t2,-t3]
  const V p= _mm256_shuffle_epi32(s, _MM_SHUFFLE(2, 3, 0, 1));   // [t1,t0,t1,t0]
  const V q= _mm256_shuffle_epi32(dd, _MM_SHUFFLE(2, 3, 0, 1));  // [t3,t2,t3,t2]
  const V iq= vmuls<P>(q, ii);                                  // [ii t3, ii t2, ..]
  const V a0= vlow<P>(vplus<P>(s, p));                          // 全レーン x0 = t0+t1
  const V a1= _mm256_shuffle_epi32(vlow<P>(vplus<P>(dd, iq)), _MM_SHUFFLE(0, 0, 0, 0));   // x1 = t2+ii t3
  const V a2= _mm256_shuffle_epi32(vlow<P>(vdiff<P>(s, p)), _MM_SHUFFLE(0, 0, 0, 0));      // x2 = t0-t1
  const V a3= _mm256_shuffle_epi32(vlow<P>(vdiff<P>(dd, iq)), _MM_SHUFFLE(0, 0, 0, 0));    // x3 = t2-ii t3
  vstore<P>(d + b, _mm256_blend_epi32(_mm256_blend_epi32(a0, a1, 0x22), _mm256_blend_epi32(a2, a3, 0x88), 0xCC));
 }
}

// 小さい段 (h <= 4) のひねり (Montgomery) と、i / i^{-1} のスカラー版。長さと向きごとに 1 回だけ作る。
template <unsigned P> struct small_cache {
 static inline thread_local u32 a[2][6][3][4]= {};
 static inline thread_local bool built[2][6]= {};
 static inline thread_local u32 i4[2]= {0, 0};
 static inline thread_local bool built_i= false;
};
template <unsigned P> const u32* small_tw(int len, int h, bool inv) {
 using C= small_cache<P>;
 const int e= __builtin_ctz(unsigned(len));
 if (!C::built[inv ? 1 : 0][e]) {
  const u32 g= groot<P>();
  const u32 wl= smont<P>(spow<P>(g, inv ? u64(P - 1) - u64(P - 1) / unsigned(len) : u64(P - 1) / unsigned(len)));
  const u32 c2= smul<P>(wl, wl), c3= smul<P>(c2, wl);
  u32* t= &C::a[inv ? 1 : 0][e][0][0];
  u32* a1= t;
  u32* a2= t + 4;
  u32* a3= t + 8;
  a1[0]= a2[0]= a3[0]= mc<P>::r;
  for (int j= 1; j < 4; ++j) a1[j]= smul<P>(a1[j - 1], wl), a2[j]= smul<P>(a2[j - 1], c2), a3[j]= smul<P>(a3[j - 1], c3);
  C::built[inv ? 1 : 0][e]= true;
 }
 (void)h;
 return &C::a[inv ? 1 : 0][e][0][0];
}
template <unsigned P> u32 small_i(bool inv_i) {
 using C= small_cache<P>;
 if (!C::built_i) {
  const u32 g= groot<P>();
  C::i4[0]= smont<P>(spow<P>(g, u64(P - 1) / 4));
  C::i4[1]= smont<P>(spow<P>(g, u64(P - 1) - u64(P - 1) / 4));
  C::built_i= true;
 }
 return C::i4[inv_i ? 1 : 0];
}

// h = len/4 が 4 以下の段 (スカラー)。順変換。
template <unsigned P> void dft_stage_small(u32* d, int n, int len) {
 const int h= len>> 2;
 const u32* tw= small_tw<P>(len, h, false);
 const u32* a1= tw;
 const u32* a2= tw + 4;
 const u32* a3= tw + 8;
 const u32 im= small_i<P>(false);
 for (int b= 0; b < n; b+= len) {
  u32* q= d + b;
  for (int j= 0; j < h; ++j) {
   const u32 u0= q[j], u1= q[j + h], u2= q[j + 2 * h], u3= q[j + 3 * h];
   const u32 t0= u0 + u2, t2= u1 + u3;
   const u32 t1= sdiff<P>(u0, u2), t3= sdiff<P>(u1, u3);
   const u32 l0= slow<P>(t0), l1= slow<P>(t1), l2= slow<P>(t2);
   const u32 pi= smul<P>(t3, im);
   const u32 s1= l1 + pi, s3= sdiff<P>(l1, pi);
   q[j]= slow<P>(l0 + l2);
   q[j + h]= smul<P>(s1, a1[j]);
   q[j + 2 * h]= smul<P>(sdiff<P>(l0, l2), a2[j]);
   q[j + 3 * h]= smul<P>(s3, a3[j]);
  }
 }
}

// h = len/4 が 4 以下の段 (スカラー)。逆変換。
template <unsigned P> void idft_stage_small(u32* d, int n, int len) {
 const int h= len>> 2;
 const u32* tw= small_tw<P>(len, h, true);
 const u32* a1= tw;
 const u32* a2= tw + 4;
 const u32* a3= tw + 8;
 const u32 ii= small_i<P>(true);
 for (int b= 0; b < n; b+= len) {
  u32* q= d + b;
  for (int j= 0; j < h; ++j) {
   const u32 u0= q[j];
   const u32 y1= smul<P>(q[j + h], a1[j]), y2= smul<P>(q[j + 2 * h], a2[j]), y3= smul<P>(q[j + 3 * h], a3[j]);
   const u32 t0= slow<P>(u0 + y2), t2= slow<P>(sdiff<P>(u0, y2));
   const u32 t1= slow<P>(y1 + y3), t3= smul<P>(sdiff<P>(y1, y3), ii);
   q[j]= slow<P>(t0 + t1);
   q[j + h]= slow<P>(t2 + t3);
   q[j + 2 * h]= slow<P>(sdiff<P>(t0, t1));
   q[j + 3 * h]= slow<P>(sdiff<P>(t2, t3));
  }
 }
}

// len = 16 の段 (h = 4)。2 ブロック (32 個) ずつ。1 ブロックは 8 レーン 2 本 ([u0|u1] と [u2|u3]) なので、
// 2 ブロック分を 128 bit ごとに組み替えて、u0+u2 などを [b0|b1] の 8 レーンにする。順変換。
// 1 ブロックだけのタイル (n = 16) はスカラーに回す。
template <unsigned P> void dft_stage_h4(u32* d, int n) {
 if (n < 32) {
  dft_stage_small<P>(d, n, 16);
  return;
 }
 const u32* tw= small_tw<P>(16, 4, false);
 const V w1= vcombine128<P>(vload128<P>(tw), vload128<P>(tw));
 const V w2= vcombine128<P>(vload128<P>(tw + 4), vload128<P>(tw + 4));
 const V w3= vcombine128<P>(vload128<P>(tw + 8), vload128<P>(tw + 8));
 const V& im= im_vec<P>();
 for (int b= 0; b + 32 <= n; b+= 32) {
  u32* q= d + b;
  const V x0= vload<P>(q), x1= vload<P>(q + 8), x2= vload<P>(q + 16), x3= vload<P>(q + 24);
  const V s0= vplus<P>(x0, x1), s1= vplus<P>(x2, x3);
  const V d0= vdiff<P>(x0, x1), d1= vdiff<P>(x2, x3);
  const V t0= vlow<P>(_mm256_permute2x128_si256(s0, s1, 0x20));  // u0+u2 (b0 | b1)
  const V t2= vlow<P>(_mm256_permute2x128_si256(s0, s1, 0x31));  // u1+u3
  const V t1= vlow<P>(_mm256_permute2x128_si256(d0, d1, 0x20));  // u0-u2
  const V t3= _mm256_permute2x128_si256(d0, d1, 0x31);           // u1-u3
  const V pi= vmuls<P>(t3, im);
  const V a1= vplus<P>(t1, pi), a3= vdiff<P>(t1, pi);
  const V o0= vlow<P>(vplus<P>(t0, t2));
  const V o1= vmul<P>(a1, w1);
  const V o2= vmul<P>(vdiff<P>(t0, t2), w2);
  const V o3= vmul<P>(a3, w3);
  vstore<P>(q, _mm256_permute2x128_si256(o0, o1, 0x20));
  vstore<P>(q + 8, _mm256_permute2x128_si256(o2, o3, 0x20));
  vstore<P>(q + 16, _mm256_permute2x128_si256(o0, o1, 0x31));
  vstore<P>(q + 24, _mm256_permute2x128_si256(o2, o3, 0x31));
 }
}

// len = 16 の段 (h = 4)。逆変換。u0 には Montgomery の 1 を掛けて、u0 と y1 を 1 本にそろえる。
template <unsigned P> void idft_stage_h4(u32* d, int n) {
 if (n < 32) {
  idft_stage_small<P>(d, n, 16);
  return;
 }
 const u32* tw= small_tw<P>(16, 4, true);
 const V wa= vcombine128<P>(vsplat128<P>(mc<P>::r), vload128<P>(tw));
 const V wb= vcombine128<P>(vload128<P>(tw + 4), vload128<P>(tw + 8));
 const V& ii= ii_vec<P>();
 for (int b= 0; b + 32 <= n; b+= 32) {
  u32* q= d + b;
  const V x0= vload<P>(q), x1= vload<P>(q + 8), x2= vload<P>(q + 16), x3= vload<P>(q + 24);
  const V y0= vmul<P>(x0, wa), y1= vmul<P>(x1, wb);
  const V y2= vmul<P>(x2, wa), y3= vmul<P>(x3, wb);
  const V s0= vplus<P>(y0, y1), s1= vplus<P>(y2, y3);
  const V d0= vdiff<P>(y0, y1), d1= vdiff<P>(y2, y3);
  const V t0= vlow<P>(_mm256_permute2x128_si256(s0, s1, 0x20));  // u0+y2
  const V t1= vlow<P>(_mm256_permute2x128_si256(s0, s1, 0x31));  // y1+y3
  const V t2= vlow<P>(_mm256_permute2x128_si256(d0, d1, 0x20));  // u0-y2
  const V t3= vmuls<P>(_mm256_permute2x128_si256(d0, d1, 0x31), ii);  // (y1-y3) i^{-1}
  const V o0= vlow<P>(vplus<P>(t0, t1));
  const V o1= vlow<P>(vplus<P>(t2, t3));
  const V o2= vlow<P>(vdiff<P>(t0, t1));
  const V o3= vlow<P>(vdiff<P>(t2, t3));
  vstore<P>(q, _mm256_permute2x128_si256(o0, o1, 0x20));
  vstore<P>(q + 8, _mm256_permute2x128_si256(o2, o3, 0x20));
  vstore<P>(q + 16, _mm256_permute2x128_si256(o0, o1, 0x31));
  vstore<P>(q + 24, _mm256_permute2x128_si256(o2, o3, 0x31));
 }
}

// len = 8 の段 (h = 2)。2 ブロック (16 個) ずつ。1 ブロックが 8 レーン 1 本 ([u0|u1|u2|u3]、各 2 レーン) なので、
// 128 bit の入れ替えで u0+u2 と u1+u3 を同じ 128 bit にそろえ、2 ブロック分を 64 bit ずつ組にする。順変換。
// 1 ブロックだけのタイル (n = 8) はスカラーに回す。
template <unsigned P> void dft_stage_h2(u32* d, int n) {
 if (n < 16) {
  dft_stage_small<P>(d, n, 8);
  return;
 }
 const u32* tw= small_tw<P>(8, 2, false);
 const V w1= _mm256_set_epi32(tw[1], tw[0], tw[1], tw[0], tw[1], tw[0], tw[1], tw[0]);
 const V w2= _mm256_set_epi32(tw[5], tw[4], tw[5], tw[4], tw[5], tw[4], tw[5], tw[4]);
 const V w3= _mm256_set_epi32(tw[9], tw[8], tw[9], tw[8], tw[9], tw[8], tw[9], tw[8]);
 const V& im= im_vec<P>();
 for (int b= 0; b + 16 <= n; b+= 16) {
  u32* q= d + b;
  const V x0= vload<P>(q), x1= vload<P>(q + 8);
  const V z0= _mm256_permute2x128_si256(x0, x0, 0x01), z1= _mm256_permute2x128_si256(x1, x1, 0x01);
  const V s0= vplus<P>(x0, z0), s1= vplus<P>(x1, z1);
  const V d0= vdiff<P>(x0, z0), d1= vdiff<P>(x1, z1);
  const V t0= vlow<P>(_mm256_unpacklo_epi64(s0, s1));  // u0+u2 (b0 | b1)
  const V t2= vlow<P>(_mm256_unpackhi_epi64(s0, s1));  // u1+u3
  const V t1= vlow<P>(_mm256_unpacklo_epi64(d0, d1));  // u0-u2
  const V t3= _mm256_unpackhi_epi64(d0, d1);           // u1-u3
  const V pi= vmuls<P>(t3, im);
  const V a1= vplus<P>(t1, pi), a3= vdiff<P>(t1, pi);
  const V o0= vlow<P>(vplus<P>(t0, t2));
  const V o1= vmul<P>(a1, w1);
  const V o2= vmul<P>(vdiff<P>(t0, t2), w2);
  const V o3= vmul<P>(a3, w3);
  // o0 は [b0 | b1 | b0 | b1] (64 bit ごと) なので、b0 は unpacklo、b1 は unpackhi から取る。
  const V u01= _mm256_unpacklo_epi64(o0, o1), u23= _mm256_unpacklo_epi64(o2, o3);
  const V v01= _mm256_unpackhi_epi64(o0, o1), v23= _mm256_unpackhi_epi64(o2, o3);
  vstore<P>(q, _mm256_permute2x128_si256(u01, u23, 0x20));
  vstore<P>(q + 8, _mm256_permute2x128_si256(v01, v23, 0x20));
 }
}

// len = 8 の段 (h = 2)。逆変換。
template <unsigned P> void idft_stage_h2(u32* d, int n) {
 if (n < 16) {
  idft_stage_small<P>(d, n, 8);
  return;
 }
 const u32* tw= small_tw<P>(8, 2, true);
 const V mv= _mm256_set_epi32(tw[9], tw[8], tw[5], tw[4], tw[1], tw[0], int(mc<P>::r), int(mc<P>::r));
 const V& ii= ii_vec<P>();
 for (int b= 0; b + 16 <= n; b+= 16) {
  u32* q= d + b;
  const V x0= vload<P>(q), x1= vload<P>(q + 8);
  const V y0= vmul<P>(x0, mv), y1= vmul<P>(x1, mv);
  const V z0= _mm256_permute2x128_si256(y0, y0, 0x01), z1= _mm256_permute2x128_si256(y1, y1, 0x01);
  const V s0= vplus<P>(y0, z0), s1= vplus<P>(y1, z1);
  const V d0= vdiff<P>(y0, z0), d1= vdiff<P>(y1, z1);
  const V t0= vlow<P>(_mm256_unpacklo_epi64(s0, s1));
  const V t1= vlow<P>(_mm256_unpackhi_epi64(s0, s1));
  const V t2= vlow<P>(_mm256_unpacklo_epi64(d0, d1));
  const V t3= vmuls<P>(_mm256_unpackhi_epi64(d0, d1), ii);
  const V o0= vlow<P>(vplus<P>(t0, t1));
  const V o1= vlow<P>(vplus<P>(t2, t3));
  const V o2= vlow<P>(vdiff<P>(t0, t1));
  const V o3= vlow<P>(vdiff<P>(t2, t3));
  // o0 は [b0 | b1 | b0 | b1] (64 bit ごと) なので、b0 は unpacklo、b1 は unpackhi から取る。
  const V u01= _mm256_unpacklo_epi64(o0, o1), u23= _mm256_unpacklo_epi64(o2, o3);
  const V v01= _mm256_unpackhi_epi64(o0, o1), v23= _mm256_unpackhi_epi64(o2, o3);
  vstore<P>(q, _mm256_permute2x128_si256(u01, u23, 0x20));
  vstore<P>(q + 8, _mm256_permute2x128_si256(v01, v23, 0x20));
 }
}

// タイル (dft_tile 以下) の残りの段をまとめて回す。順変換。
template <unsigned P> void dft_stages_small(u32* d, int n) {
 int len= n;
 for (; len >= 32; len>>= 2) dft_stage_vec<P>(d, n, len);
 if (len == 16) dft_stage_h4<P>(d, n), len= 4;
 if (len == 8) dft_stage_h2<P>(d, n), len= 2;
 if (len == 4) {
  if (n >= 8) dft_stage_h1<P>(d, n);
  else dft_stage_small<P>(d, n, 4);
  len= 1;
 }
 if (len == 2) dft_stage_r2<P>(d, n);
}
// タイル (dft_tile 以下) の段を、小さい方から順に回す。逆変換。
template <unsigned P> void idft_stages_small(u32* d, int n) {
 const bool odd_e= __builtin_ctz(unsigned(n)) & 1;
 if (odd_e) {
  dft_stage_r2<P>(d, n);
  if (n >= 8) idft_stage_h2<P>(d, n);
  for (int len= 32; len <= n; len<<= 2) idft_stage_vec<P>(d, n, len);
 } else {
  if (n >= 8) idft_stage_h1<P>(d, n);
  else idft_stage_small<P>(d, n, 4);
  if (n >= 16) idft_stage_h4<P>(d, n);
  for (int len= 64; len <= n; len<<= 2) idft_stage_vec<P>(d, n, len);
 }
}

// DIF。a[i] に Σ_j a[j] ω^{j k} が入る。k は位置 i の 4 進の桁を逆にした数 (2 の指数が奇数なら最後の基数 2 の段で最上位の桁が最下位に来る)。
template <unsigned P> void to_mont(u32* d, int n) {
 const V r2v= vsplat<P>(mc<P>::r2);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(d + i, vmuls<P>(vload<P>(d + i), r2v));
 for (; i < n; ++i) d[i]= smont<P>(d[i]);
}
template <unsigned P> void from_mont(u32* d, int n) {
 const V onev= vsplat<P>(1);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(d + i, vmuls<P>(vload<P>(d + i), onev));
 for (; i < n; ++i) d[i]= smul<P>(d[i], 1);
}
// 段だけ。表現はそのまま (入力が Montgomery なら出力も Montgomery)。
template <unsigned P> void dft_stages(u32* d, int n) {
 if (n <= 1) return;
 // 大きい段 (タイルより長い段) は配列全体をなめる。タイルは段の長さに合わせて 4 で割って決める。
 int tile= n;
 while (tile > dft_tile) tile>>= 2;
 for (int len= n; len > tile; len>>= 2) dft_stage_vec<P>(d, n, len);
 // 残りの段はタイルごとに、タイルを L1 に載せたまま回す。
 for (int b= 0; b < n; b+= tile) dft_stages_small<P>(d + b, tile);
}
// 段だけ (逆変換)。段ごとの 1/4 は掛けない。
template <unsigned P> void idft_stages(u32* d, int n) {
 if (n <= 1) return;
 // 小さい段はタイルごとに、大きい段は配列全体をなめる。タイルは段の長さに合わせて 4 で割って決める。
 int tile= n;
 while (tile > dft_tile) tile>>= 2;
 for (int b= 0; b < n; b+= tile) idft_stages_small<P>(d + b, tile);
 for (int len= tile<< 2; len <= n; len<<= 2) idft_stage_vec<P>(d, n, len);
}

// Montgomery の値に c (ふつうの値) を掛ける。c = n^{-1} なら 1/n を掛けながらふつうの値に戻る。
template <unsigned P> void scale_by(u32* d, int n, u32 c) {
 const V cv= vsplat<P>(c);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(d + i, vmuls<P>(vload<P>(d + i), cv));
 for (; i < n; ++i) d[i]= smul<P>(d[i], c);
}

// 以下、畳み込み (5 本目)。ひねりを全レーン同じにし、8 レーンを葉の 8 個の係数にして、段をベクトルの添字の上の
// DFT にする。葉の上の長さ 8 の DFT は、8 次の環 x^8 - w (w = η^{葉の位置の桁を逆にした数}) の積に置き換える。
// 値はふつうの表現のまま持ち、ひねりは Shoup の方法で掛ける。葉の積は Montgomery の MAC で、R^{-1} が 1 回付く。

// 32 bit の下位だけの積。intrinsics の vpmulld は下位 32 bit だけなので符号は問わない。
// SIMDe の mullo は符号付きで掛けて UBSan に鳴るので、SIMDe のときは 2 本の mul_epu32 で作る。
#ifndef NEO_NTT_SIMDE
template <unsigned P> V vpmulld(V a, V b) { return _mm256_mullo_epi32(a, b); }
#else
template <unsigned P> V vpmulld(V a, V b) {
 const V e= _mm256_mul_epu32(a, b);
 const V o= _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32));
 return _mm256_blend_epi32(e, _mm256_slli_epi64(o, 32), 0xAA);
}
#endif

// Shoup の掛け算 (w と wi は全レーン同じ)。x < 2^32、w < P、wi = floor(w 2^32 / P)。結果は 2P 未満。
template <unsigned P> V vshoups(V x, V w, V wi) {
 const V pv= vsplat<P>(P);
 const V qe= _mm256_mul_epu32(x, wi);
 const V qo= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), wi);
 const V q= _mm256_blend_epi32(_mm256_srli_epi64(qe, 32), qo, 0xAA);
 return _mm256_sub_epi32(vpmulld<P>(x, w), vpmulld<P>(q, pv));
}

template <unsigned P> u32 shoup_q(u32 w) { return u32((u64(w) << 32) / P); }

template <unsigned P> u32 im_normal() {
 static const u32 v= spow<P>(groot<P>(), u64(P - 1) / 4);
 return v;
}
template <unsigned P> u32 ii_normal() {
 static const u32 v= spow<P>(groot<P>(), u64(P - 1) - u64(P - 1) / 4);
 return v;
}

// dst[i] = src[i] * c mod P (0 <= i < n)。c は P 未満で、結果も P 未満。
template <unsigned P> void table_mul(u32* dst, const u32* src, int n, u32 c) {
 const u32 cq= shoup_q<P>(c);
 const V cv= vsplat<P>(c), cqv= vsplat<P>(cq);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(dst + i, vcanon<P>(vshoups<P>(vload<P>(src + i), cv, cqv)));
 for (; i < n; ++i) dst[i]= u32(u64(src[i]) * c % P);
}
// q[i] = floor(w[i] 2^32 / P)。r = w[i] 2^32 mod P とすると q[i] P = w[i] 2^32 - r なので、下位 32 bit で q[i] = r * (-P^{-1})。
template <unsigned P> void table_quot(u32* q, const u32* w, int n) {
 const V r2= vsplat<P>(mc<P>::r2), niv= vsplat<P>(mc<P>::ni);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(q + i, vpmulld<P>(vcanon<P>(vmuls<P>(vload<P>(w + i), r2)), niv));
 for (; i < n; ++i) q[i]= shoup_q<P>(w[i]);
}

// 段 (ベクトル数 L) のひねり。長さ m の DFT の、L の段の根は η_m^{m/L}。
// h = L/4 個ずつ、[w1|w2|w3|s1|s2|s3]。
template <unsigned P> struct stage_tables {
 static inline thread_local u32* t[2][26]= {};
};
template <unsigned P> const u32* stage_table(int m, int L, bool inv) {
 u32*& tb= stage_tables<P>::t[inv ? 1 : 0][__builtin_ctz(unsigned(L))];
 if (!tb) {
  const int h= L >> 2;
  tb= table_alloc(6 * h);
  const u64 e= u64(P - 1) / unsigned(m) * unsigned(m / L);
  const u32 rl= spow<P>(groot<P>(), inv ? u64(P - 1) - e : e);
  // w[0..n) から w[n..2n) を、比 r^n を掛けて作る。
  u32* w= tb;
  for (u32 r : {rl, u32(u64(rl) * rl % P), u32(u64(rl) * rl % P * rl % P)}) {
   w[0]= 1;
   for (int n= 1; n < h; n*= 2) table_mul<P>(w + n, w, n, r), r= u32(u64(r) * r % P);
   w+= h;
  }
  table_quot<P>(w, tb, 3 * h);
 }
 return tb;
}

// 葉の重み w[i] = η^{rev(i)} の表 (m 個) と商。rev は i の桁を逆にした数で、桁は 4 進、指数が奇数なら最下位だけ 2 進。
template <unsigned P> struct leaf_tables {
 static inline thread_local u32* t[26]= {};
};
template <unsigned P> const u32* leaf_table(int m) {
 const int e= __builtin_ctz(unsigned(m));
 u32*& tb= leaf_tables<P>::t[e];
 if (!tb) {
  tb= table_alloc(2 * m);
  const u32 eta= spow<P>(groot<P>(), u64(P - 1) / unsigned(m));
  u32* w= tb;
  // 桁を下から 1 つずつ足す。長さ n の表の次の桁が d のところは、桁の逆順での重み g = n d 桁目の比を掛けたもの。
  w[0]= 1;
  int n= 1;
  if (e & 1) w[1]= P - 1, n= 2;  // 2 進の桁は逆順では最上位に来て、η^{m/2} = -1
  for (int g= m >> (e & 1 ? 3 : 2); n < m; n*= 4, g>>= 2) {
   const u32 r= spow<P>(eta, u64(g));
   for (int d= 1; d < 4; ++d) table_mul<P>(w + d * n, w + (d - 1) * n, n, r);
  }
  table_quot<P>(w + m, w, m);
 }
 return tb;
}

// 段 (ベクトル数 4) はひねりがすべて 1 なので、掛け算を省く。
template <unsigned P> void stage4v_h1(u32* d, int nv, bool inv) {
 const u32 imn= inv ? ii_normal<P>() : im_normal<P>();
 const V im= vsplat<P>(imn), imq= vsplat<P>(shoup_q<P>(imn));
 for (int b= 0; b < nv; b+= 4) {
  u32* p= d + 8 * b;
  const V u0= vload<P>(p), u1= vload<P>(p + 8), u2= vload<P>(p + 16), u3= vload<P>(p + 24);
  if (!inv) {
   const V t0= vplus<P>(u0, u2), t2= vplus<P>(u1, u3);
   const V t1= vdiff<P>(u0, u2), t3= vdiff<P>(u1, u3);
   const V l0= vlow<P>(t0), l1= vlow<P>(t1), l2= vlow<P>(t2);
   const V pi= vshoups<P>(vlow<P>(t3), im, imq);
   vstore<P>(p, vlow<P>(vplus<P>(l0, l2)));
   vstore<P>(p + 8, vlow<P>(vplus<P>(l1, pi)));
   vstore<P>(p + 16, vlow<P>(vdiff<P>(l0, l2)));
   vstore<P>(p + 24, vlow<P>(vdiff<P>(l1, pi)));
  } else {
   const V y2= vlow<P>(u2);
   const V y1= vlow<P>(u1), y3= vlow<P>(u3);
   const V t0= vlow<P>(vplus<P>(u0, y2)), t2= vlow<P>(vdiff<P>(u0, y2));
   const V t1= vlow<P>(vplus<P>(y1, y3)), t3= vshoups<P>(vlow<P>(vdiff<P>(y1, y3)), im, imq);
   vstore<P>(p, vlow<P>(vplus<P>(t0, t1)));
   vstore<P>(p + 8, vlow<P>(vplus<P>(t2, t3)));
   vstore<P>(p + 16, vlow<P>(vdiff<P>(t0, t1)));
   vstore<P>(p + 24, vlow<P>(vdiff<P>(t2, t3)));
  }
 }
}

// 段 (ベクトル数 L) の順変換 (DIF) と逆変換 (DIT)。L は 4 以上。
template <unsigned P> void stage4v(u32* d, int nv, int m, int L, bool inv, int pad= 0) {
 const int h= L >> 2;
 if (h == 1) {
  stage4v_h1<P>(d, nv, inv);
  return;
 }
 const u32* t= stage_table<P>(m, L, inv);
 const u32 *w1= t, *w2= t + h, *w3= t + 2 * h;
 const u32 *s1= t + 3 * h, *s2= t + 4 * h, *s3= t + 5 * h;
 const u32 imn= inv ? ii_normal<P>() : im_normal<P>();
 const V im= vsplat<P>(imn), imq= vsplat<P>(shoup_q<P>(imn));
 for (int b= 0; b < nv; b+= L) {
  u32* p= d + 8 * b;
  for (int j= 0; j < h; ++j) {
   if (j & pad) {
    j+= pad - 1;
    continue;
   }
   const V W1= vsplat<P>(w1[j]), W2= vsplat<P>(w2[j]), W3= vsplat<P>(w3[j]);
   const V S1= vsplat<P>(s1[j]), S2= vsplat<P>(s2[j]), S3= vsplat<P>(s3[j]);
   if (!inv) {
    const V u0= vload<P>(p + 8 * j), u1= vload<P>(p + 8 * (j + h)), u2= vload<P>(p + 8 * (j + 2 * h)), u3= vload<P>(p + 8 * (j + 3 * h));
    const V t0= vplus<P>(u0, u2), t2= vplus<P>(u1, u3);
    const V t1= vdiff<P>(u0, u2), t3= vdiff<P>(u1, u3);
    const V l0= vlow<P>(t0), l1= vlow<P>(t1), l2= vlow<P>(t2);
    const V pi= vshoups<P>(vlow<P>(t3), im, imq);
    const V a1= vplus<P>(l1, pi), a3= vdiff<P>(l1, pi);
    vstore<P>(p + 8 * j, vlow<P>(vplus<P>(l0, l2)));
    vstore<P>(p + 8 * (j + h), vshoups<P>(a1, W1, S1));
    vstore<P>(p + 8 * (j + 2 * h), vshoups<P>(vlow<P>(vdiff<P>(l0, l2)), W2, S2));
    vstore<P>(p + 8 * (j + 3 * h), vshoups<P>(a3, W3, S3));
   } else {
    const V y1= vshoups<P>(vload<P>(p + 8 * (j + h)), W1, S1);
    const V y2= vshoups<P>(vload<P>(p + 8 * (j + 2 * h)), W2, S2);
    const V y3= vshoups<P>(vload<P>(p + 8 * (j + 3 * h)), W3, S3);
    const V u0= vload<P>(p + 8 * j);
    const V t0= vlow<P>(vplus<P>(u0, y2)), t2= vlow<P>(vdiff<P>(u0, y2));
    const V t1= vlow<P>(vplus<P>(y1, y3)), t3= vshoups<P>(vlow<P>(vdiff<P>(y1, y3)), im, imq);
    vstore<P>(p + 8 * j, vlow<P>(vplus<P>(t0, t1)));
    vstore<P>(p + 8 * (j + h), vlow<P>(vplus<P>(t2, t3)));
    vstore<P>(p + 8 * (j + 2 * h), vlow<P>(vdiff<P>(t0, t1)));
    vstore<P>(p + 8 * (j + 3 * h), vlow<P>(vdiff<P>(t2, t3)));
   }
  }
 }
}

// 段 (ベクトル数 L) の、長さをコンパイル時に決めた版 (タイルの中の段)。
template <unsigned P, int L> void stage4v_c(u32* d, int nv, int m, bool inv) {
 constexpr int h= L >> 2;
 if constexpr (h == 1) {
  stage4v_h1<P>(d, nv, inv);
  return;
 }
 const u32* t= stage_table<P>(m, L, inv);
 const u32 *w1= t, *w2= t + h, *w3= t + 2 * h;
 const u32 *s1= t + 3 * h, *s2= t + 4 * h, *s3= t + 5 * h;
 const u32 imn= inv ? ii_normal<P>() : im_normal<P>();
 const V im= vsplat<P>(imn), imq= vsplat<P>(shoup_q<P>(imn));
 for (int b= 0; b < nv; b+= L) {
  u32* p= d + 8 * b;
#pragma GCC unroll 2
  for (int j= 0; j < h; ++j) {
   const V W1= vsplat<P>(w1[j]), W2= vsplat<P>(w2[j]), W3= vsplat<P>(w3[j]);
   const V S1= vsplat<P>(s1[j]), S2= vsplat<P>(s2[j]), S3= vsplat<P>(s3[j]);
   if (!inv) {
    const V u0= vload<P>(p + 8 * j), u1= vload<P>(p + 8 * (j + h)), u2= vload<P>(p + 8 * (j + 2 * h)), u3= vload<P>(p + 8 * (j + 3 * h));
    const V t0= vplus<P>(u0, u2), t2= vplus<P>(u1, u3);
    const V t1= vdiff<P>(u0, u2), t3= vdiff<P>(u1, u3);
    const V l0= vlow<P>(t0), l1= vlow<P>(t1), l2= vlow<P>(t2);
    const V pi= vshoups<P>(vlow<P>(t3), im, imq);
    const V a1= vplus<P>(l1, pi), a3= vdiff<P>(l1, pi);
    vstore<P>(p + 8 * j, vlow<P>(vplus<P>(l0, l2)));
    vstore<P>(p + 8 * (j + h), vshoups<P>(a1, W1, S1));
    vstore<P>(p + 8 * (j + 2 * h), vshoups<P>(vlow<P>(vdiff<P>(l0, l2)), W2, S2));
    vstore<P>(p + 8 * (j + 3 * h), vshoups<P>(a3, W3, S3));
   } else {
    const V y1= vshoups<P>(vload<P>(p + 8 * (j + h)), W1, S1);
    const V y2= vshoups<P>(vload<P>(p + 8 * (j + 2 * h)), W2, S2);
    const V y3= vshoups<P>(vload<P>(p + 8 * (j + 3 * h)), W3, S3);
    const V u0= vload<P>(p + 8 * j);
    const V t0= vlow<P>(vplus<P>(u0, y2)), t2= vlow<P>(vdiff<P>(u0, y2));
    const V t1= vlow<P>(vplus<P>(y1, y3)), t3= vshoups<P>(vlow<P>(vdiff<P>(y1, y3)), im, imq);
    vstore<P>(p + 8 * j, vlow<P>(vplus<P>(t0, t1)));
    vstore<P>(p + 8 * (j + h), vlow<P>(vplus<P>(t2, t3)));
    vstore<P>(p + 8 * (j + 2 * h), vlow<P>(vdiff<P>(t0, t1)));
    vstore<P>(p + 8 * (j + 3 * h), vlow<P>(vdiff<P>(t2, t3)));
   }
  }
 }
}

// 段 (ベクトル数 2) の順変換と逆変換。ひねりは 1。
template <unsigned P> void stage2v(u32* d, int nv) {
 for (int b= 0; b < nv; b+= 2) {
  const V u0= vload<P>(d + 8 * b), u1= vload<P>(d + 8 * (b + 1));
  vstore<P>(d + 8 * b, vlow<P>(vplus<P>(u0, u1)));
  vstore<P>(d + 8 * (b + 1), vlow<P>(vdiff<P>(u0, u1)));
 }
}

// タイル (NV ベクトル) の段の列。L = NV, NV/4, …, 4 (2 の指数が奇数なら 8 のあと 2)。
template <unsigned P, int NV, int L> struct tile_seq {
 static void fwd(u32* d, int m) { stage4v_c<P, L>(d, NV, m, false); tile_seq<P, NV, L / 4>::fwd(d, m); }
 static void inv(u32* d, int m) { tile_seq<P, NV, L / 4>::inv(d, m); stage4v_c<P, L>(d, NV, m, true); }
};
template <unsigned P, int NV> struct tile_seq<P, NV, 1> {
 static void fwd(u32*, int) {}
 static void inv(u32*, int) {}
};
template <unsigned P, int NV> struct tile_seq<P, NV, 2> {
 static void fwd(u32* d, int) { stage2v<P>(d, NV); }
 static void inv(u32* d, int) { stage2v<P>(d, NV); }
};
template <unsigned P, int NV> struct tile_seq<P, NV, 4> {
 static void fwd(u32* d, int) { stage4v_h1<P>(d, NV, false); }
 static void inv(u32* d, int) { stage4v_h1<P>(d, NV, true); }
};

// 葉の積 (mod x^8 - w)。窓 [w a, a] を 16 個の作業に置き、8 回の読み出しで回転を作る。
// 窓のストアと読み出しが近いと待つので、呼び出し側で 1 つ先の窓を作ってから今の積を取る。
// 積は Montgomery の MAC で、R^{-1} が 1 回付く。奇数レーンの積は 1 つ前の窓の読み出しの偶数レーンを使う。
template <unsigned P> void leaf_build(u32* buf, u32* cb, V ya, V yb, V wv, V wq) {
 vstore<P>(buf, vshoups<P>(ya, wv, wq));
 vstore<P>(buf + 8, ya);
 vstore<P>(cb, yb);
}
template <unsigned P> V leaf_mac(const u32* buf, const u32* cb) {
 const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
 V prev= vload<P>(buf + 8);
 V e, o;
 {
  const V y0= vsplat<P>(cb[0]);
  e= _mm256_mul_epu32(prev, y0);
  o= _mm256_mul_epu32(_mm256_srli_epi64(prev, 32), y0);
 }
 for (int i= 1; i < 8; ++i) {
  const V x= vload<P>(buf + 8 - i);
  const V yi= vsplat<P>(cb[i]);
  e= _mm256_add_epi64(e, _mm256_mul_epu32(x, yi));
  o= _mm256_add_epi64(o, _mm256_mul_epu32(prev, yi));
  prev= x;
 }
 e= _mm256_add_epi64(e, _mm256_mul_epu32(_mm256_mul_epu32(e, niv), pv));
 o= _mm256_add_epi64(o, _mm256_mul_epu32(_mm256_mul_epu32(o, niv), pv));
 return _mm256_blend_epi32(_mm256_srli_epi64(e, 32), o, 0xAA);
}

// タイル (NV ベクトル) を、順変換の下の段、葉の積、逆変換の下の段まで回す。段の長さはコンパイル時に決まる。
template <unsigned P, int NV> void tile_work_c(u32* fa, u32* fb, int m, int B, bool square, V sc, V scq) {
 tile_seq<P, NV, NV>::fwd(fa, m);
 if (!square) tile_seq<P, NV, NV>::fwd(fb, m);
 const u32* lw= leaf_table<P>(m);
 const u32* lq= lw + m;
 // 窓は 1 つ先に作る (ストアした窓をすぐ読むと待つため)。
 alignas(32) u32 buf[2][16], cb[2][8];
 auto build= [&](int i, int slot) {
  const V ya= vcanon<P>(vload<P>(fa + 8 * i));
  const V yb= square ? ya : vcanon<P>(vload<P>(fb + 8 * i));
  leaf_build<P>(buf[slot], cb[slot], ya, yb, vsplat<P>(lw[B + i]), vsplat<P>(lq[B + i]));
 };
 build(0, 0);
 for (int i= 0; i < NV; ++i) {
  if (i + 1 < NV) build(i + 1, (i + 1) & 1);
  const V c= leaf_mac<P>(buf[i & 1], cb[i & 1]);
  vstore<P>(fa + 8 * i, vlow<P>(vshoups<P>(c, sc, scq)));
 }
 tile_seq<P, NV, NV>::inv(fa, m);
}

// タイル (nv ベクトル、全体では m ベクトル、先頭はベクトル B) を回す。nv は 16, 32, …, 256 のどれか。
template <unsigned P> void tile_work(u32* fa, u32* fb, int m, int nv, int B, bool square, V sc, V scq) {
 switch (nv) {
  case 16: tile_work_c<P, 16>(fa, fb, m, B, square, sc, scq); break;
  case 32: tile_work_c<P, 32>(fa, fb, m, B, square, sc, scq); break;
  case 64: tile_work_c<P, 64>(fa, fb, m, B, square, sc, scq); break;
  case 128: tile_work_c<P, 128>(fa, fb, m, B, square, sc, scq); break;
  case 256: tile_work_c<P, 256>(fa, fb, m, B, square, sc, scq); break;
  default: std::abort();
 }
}

// 深さ優先で区画を回す。
template <unsigned P> void rec(u32* fa, u32* fb, int nv, int m, int B, bool square, V sc, V scq) {
 if (nv <= tile_vec) {
  tile_work<P>(fa, fb, m, nv, B, square, sc, scq);
  return;
 }
 const int h= nv >> 2;
 if (square) stage4v<P>(fa, nv, m, nv, false);
 else stage4v<P>(fa, nv, m, nv, false), stage4v<P>(fb, nv, m, nv, false);
 for (int t= 0; t < 4; ++t) rec<P>(fa + 8 * t * h, fb + 8 * t * h, h, m, B + t * h, square, sc, scq);
 stage4v<P>(fa, nv, m, nv, true);
}

// 以下、変換した値 (NttTransform) を作り置きする口。段の順と並びは rec と同じで、
// 葉の積 (mod x^8 - w) を外から取れるように、順変換・葉の積・逆変換を 3 つに分ける。
// 値はふつうの表現で持つ (rec の葉の積と同じ)。

// タイル (nv ベクトル、全体では m ベクトル) の下の段の順変換だけ。
template <unsigned P> void tile_fwd(u32* d, int m, int nv) {
 switch (nv) {
  case 16: tile_seq<P, 16, 16>::fwd(d, m); break;
  case 32: tile_seq<P, 32, 32>::fwd(d, m); break;
  case 64: tile_seq<P, 64, 64>::fwd(d, m); break;
  case 128: tile_seq<P, 128, 128>::fwd(d, m); break;
  case 256: tile_seq<P, 256, 256>::fwd(d, m); break;
  default: std::abort();
 }
}
// タイルの下の段の逆変換だけ。
template <unsigned P> void tile_inv(u32* d, int m, int nv) {
 switch (nv) {
  case 16: tile_seq<P, 16, 16>::inv(d, m); break;
  case 32: tile_seq<P, 32, 32>::inv(d, m); break;
  case 64: tile_seq<P, 64, 64>::inv(d, m); break;
  case 128: tile_seq<P, 128, 128>::inv(d, m); break;
  case 256: tile_seq<P, 256, 256>::inv(d, m); break;
  default: std::abort();
 }
}
// 全体の順変換。rec の順変換の側だけを回す (葉の積と逆変換はしない)。
struct no_leaf {
 void operator()(int, int) const {}
};
template <unsigned P, class F= no_leaf> void fwd_full(u32* d, int nv, int m, int pad= 0, int B= 0, const F& leaf= {}) {
 const int h= nv >> 2;
 if (pad >= h || nv < 64) pad= 0;
 if (nv <= tile_vec && !pad) {
  tile_fwd<P>(d, m, nv);
  leaf(B, nv);
  return;
 }
 stage4v<P>(d, nv, m, nv, false, pad);
 for (int t= 0; t < 4; ++t) fwd_full<P>(d + 8 * t * h, h, m, pad, B + t * h, leaf);
}
// 全体の逆変換。rec の逆変換の側だけを回す。段ごとの 1/4 は掛けない (呼ぶ側が 8/l を掛ける)。
template <unsigned P, class F= no_leaf> void inv_full(u32* d, int nv, int m, int pad= 0, int B= 0, const F& leaf= {}) {
 const int h= nv >> 2;
 if (pad >= h || nv < 64) pad= 0;
 if (nv <= tile_vec && !pad) {
  leaf(B, nv);
  tile_inv<P>(d, m, nv);
  return;
 }
 for (int t= 0; t < 4; ++t) inv_full<P>(d + 8 * t * h, h, m, pad, B + t * h, leaf);
 stage4v<P>(d, nv, m, nv, true, pad);
}

// 葉ごとの積 (mod x^8 - w)。dst = c a b、add なら dst += c a b (c はふつうの値)。a、b、dst は葉 m 個の変換で、dst は a や b と同じでもよい。
// 葉の MAC は R^{-1} を 1 回付けるので、c R を掛けてそろえる。
template <unsigned P, bool add> void leaf_mul(u32* dst, const u32* a, const u32* b, int m, u32 c) {
 const u32* lw= leaf_table<P>(m);
 const u32* lq= lw + m;
 alignas(32) u32 buf[2][16], cb[2][8];
 auto build= [&](int i, int slot) {
  const V ya= vcanon<P>(vload<P>(a + 8 * i));
  const V yb= vcanon<P>(vload<P>(b + 8 * i));
  leaf_build<P>(buf[slot], cb[slot], ya, yb, vsplat<P>(lw[i]), vsplat<P>(lq[i]));
 };
 build(0, 0);
 const u32 r= u32(u64(mc<P>::r) * c % P);
 const V rv= vsplat<P>(r), rq= vsplat<P>(shoup_q<P>(r));
 for (int i= 0; i < m; ++i) {
  if (i + 1 < m) build(i + 1, (i + 1) & 1);
  V x= vlow<P>(vshoups<P>(leaf_mac<P>(buf[i & 1], cb[i & 1]), rv, rq));
  if constexpr (add) x= vlow<P>(vplus<P>(vload<P>(dst + 8 * i), x));
  vstore<P>(dst + 8 * i, x);
 }
}
// dst += a (葉ごと)。
template <unsigned P> void leaf_add(u32* dst, const u32* a, int m) {
 for (int i= 0; i < m; ++i) vstore<P>(dst + 8 * i, vlow<P>(vplus<P>(vload<P>(dst + 8 * i), vload<P>(a + 8 * i))));
}
// ふつうの値に c (ふつうの値) を掛ける (Shoup)。逆変換の 8/l に使う。
template <unsigned P> u32 shoup_mul(u32 x, u32 w) {
 const u32 q= u32((u64(x) * shoup_q<P>(w)) >> 32);
 return u32(u64(x) * w - u64(q) * P);
}
template <unsigned P> void scale_shoup(u32* d, int n, u32 c) {
 const V cv= vsplat<P>(c), cq= vsplat<P>(shoup_q<P>(c));
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(d + i, vshoups<P>(vload<P>(d + i), cv, cq));
 for (; i < n; ++i) d[i]= shoup_mul<P>(d[i], c);
}

// 以下、Graeffe の積。葉は x^8 - w で割った余りなので、x を -x に替えても同じ葉に収まる。
// 重みが w と -w の葉を対にすると、x^2 = u の多項式としては u^4 - w と u^4 + w の余りになり、2 つを合わせると長さ半分の変換の葉 (u^8 - w^2) になる。
// 8 組の対をまとめて転置し、葉 1 つを 1 レーンに置いて係数ごとの積を回す。

// 対 k の、重みが w の葉の位置。-w の葉は pair_gap だけ先にある。桁は 4 進で、2 の指数が奇数なら最下位だけ 2 進 (leaf_table と同じ)。
inline int pair_leaf(int k, bool odd) { return odd ? 2 * k : ((k >> 1) << 2) | (k & 1); }
inline int pair_gap(bool odd) { return odd ? 1 : 2; }
// 対の表。8 組ごとに [w | w の商 | c | c の商] の 32 個で、c = R / (m w)。
template <unsigned P> struct pair_tables {
 static inline thread_local u32* t[26]= {};
};
template <unsigned P> const u32* pair_table(int m) {
 const int e= __builtin_ctz(unsigned(m));
 u32*& tb= pair_tables<P>::t[e];
 if (!tb) {
  tb= table_alloc(2 * m);
  const u32* w= leaf_table<P>(m);
  // 1 / w は w の指数の符号を変えたもの。w の 8 個を掛け合わせて逆元を 1 回だけ取り、順に分ける。
  for (int k= 0; k < m / 2; k+= 8) {
   u32* p= tb + 4 * k;
   u64 pre[9]= {1};
   for (int i= 0; i < 8; ++i) p[i]= w[pair_leaf(k + i, e & 1)], pre[i + 1]= pre[i] * p[i] % P;
   u64 inv= u64(spow<P>(u32(pre[8]), P - 2)) * inv_n_scalar<P>(m) % P * mc<P>::r % P;
   for (int i= 7; i >= 0; --i) p[16 + i]= u32(inv * pre[i] % P), inv= inv * p[i] % P;
   for (int i= 0; i < 8; ++i) p[8 + i]= shoup_q<P>(p[i]), p[24 + i]= shoup_q<P>(p[16 + i]);
  }
 }
 return tb;
}
// Shoup の掛け算 (w と wi がレーンごとに違うとき)。
template <unsigned P> V vshoupl(V x, V w, V wi) {
 const V qe= _mm256_mul_epu32(x, wi);
 const V qo= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(wi, 32));
 const V q= _mm256_blend_epi32(_mm256_srli_epi64(qe, 32), qo, 0xAA);
 return _mm256_sub_epi32(vpmulld<P>(x, w), vpmulld<P>(q, vsplat<P>(P)));
}
// 8 x 8 の転置。
inline void transpose8(V* r) {
 V t[8], u[8];
#pragma GCC unroll 4
 for (int i= 0; i < 8; i+= 2) t[i]= _mm256_unpacklo_epi32(r[i], r[i + 1]), t[i + 1]= _mm256_unpackhi_epi32(r[i], r[i + 1]);
#pragma GCC unroll 4
 for (int i= 0; i < 4; ++i) {
  const int j= (i & 1) | ((i & 2) << 1);
  u[2 * i]= _mm256_unpacklo_epi64(t[j], t[j + 2]), u[2 * i + 1]= _mm256_unpackhi_epi64(t[j], t[j + 2]);
 }
#pragma GCC unroll 4
 for (int i= 0; i < 4; ++i) r[i]= _mm256_permute2x128_si256(u[i], u[i + 4], 0x20), r[i + 4]= _mm256_permute2x128_si256(u[i], u[i + 4], 0x31);
}
// 対 k, ..., k + 7 の片側 (先頭が d) の葉を読み、r[j] のレーン i を i 番目の葉の x^j の係数にする。値は P 未満。
template <unsigned P> void load_pairs(const u32* d, int k, bool odd, V* r) {
#pragma GCC unroll 8
 for (int i= 0; i < 8; ++i) r[i]= vcanon<P>(vload<P>(d + 8 * pair_leaf(k + i, odd)));
 transpose8(r);
}
// 64 bit の和 (偶数レーンと奇数レーン)。
struct sum64 {
 V e= _mm256_setzero_si256(), o= _mm256_setzero_si256();
 // x y を足す。twice なら 2 倍して足す。
 void add(V x, V y, bool twice= false) {
  V a= _mm256_mul_epu32(x, y), b= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
  if (twice) a= _mm256_add_epi64(a, a), b= _mm256_add_epi64(b, b);
  e= _mm256_add_epi64(e, a), o= _mm256_add_epi64(o, b);
 }
 // R で割って 2P 未満に落とす。和は 8 P^2 以下。
 template <unsigned P> V reduce() const {
  const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
  const V a= _mm256_add_epi64(e, _mm256_mul_epu32(_mm256_mul_epu32(e, niv), pv));
  const V b= _mm256_add_epi64(o, _mm256_mul_epu32(_mm256_mul_epu32(o, niv), pv));
  return vlow<P>(_mm256_blend_epi32(_mm256_srli_epi64(a, 32), b, 0xAA));
 }
};
// 奇数番目の係数の符号を変える (x を -x に替える)。
template <unsigned P> void negate_odd(V* r) {
 for (int j= 1; j < 8; j+= 2) r[j]= _mm256_sub_epi32(vsplat<P>(P), r[j]);
}
// dst(x^2) x^par = a(x) b(-x) の、次数の偶奇が par の部分。a と b は葉 m 個の変換、dst は葉 m / 2 個の変換で、dst は a や b と同じでもよい。
template <unsigned P, int par, bool square> void graeffe(u32* dst, const u32* a, const u32* b, int m, int k0, int k1) {
 const bool odd= __builtin_ctz(unsigned(m)) & 1;
 const u32* t= pair_table<P>(m) + 4 * k0;
 const u32 h= u32(u64(mc<P>::r) * inv_n_scalar<P>(m) % P);  // R / m
 const V hv= vsplat<P>(h), hq= vsplat<P>(shoup_q<P>(h));
 for (int k= k0; k < k1; k+= 8, t+= 32) {
  const V w= vload<P>(t), wq= vload<P>(t + 8), c= vload<P>(t + 16), cq= vload<P>(t + 24);
  V s[2][4];
  for (int sg= 0; sg < 2; ++sg) {
   const int o= sg * 8 * pair_gap(odd);
   V x[8], y[8], z[8];
   load_pairs<P>(a + o, k, odd, x);
   if constexpr (square) std::copy(x, x + 8, y);
   else load_pairs<P>(b + o, k, odd, y);
   negate_odd<P>(y);
#pragma GCC unroll 8
   for (int j= square ? 4 : 1 + par; j < 8; ++j) z[j]= vcanon<P>(vshoupl<P>(y[j], w, wq)), z[j]= sg ? _mm256_sub_epi32(vsplat<P>(P), z[j]) : z[j];
#pragma GCC unroll 4
   for (int r= 0; r < 4; ++r) {
    const int d= 2 * r + par;
    sum64 v;
#pragma GCC unroll 8
    for (int i= 0; i < 8; ++i) {
     const int j= (d - i) & 7;
     if (square && i > j) continue;
     v.add(x[i], i <= d ? y[j] : z[j], square && i < j);
    }
    s[sg][r]= v.template reduce<P>();
   }
  }
  V r[8];
#pragma GCC unroll 4
  for (int i= 0; i < 4; ++i) r[i]= vshoups<P>(vplus<P>(s[0][i], s[1][i]), hv, hq), r[i + 4]= vshoupl<P>(vdiff<P>(s[0][i], s[1][i]), c, cq);
  transpose8(r);
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) vstore<P>(dst + 8 * (k + i), r[i]);
 }
}
// dst(x) = p(x^2) q(-x)。p は葉 m / 2 個、q と dst は葉 m 個の変換で、dst は q と同じでもよい。
template <unsigned P> void graeffe_up(u32* dst, const u32* p, const u32* q, int m, int k0, int k1) {
 const bool odd= __builtin_ctz(unsigned(m)) & 1;
 const u32* t= pair_table<P>(m) + 4 * k0;
 const u32 h= u32(u64(mc<P>::r) * inv_n_scalar<P>(m) % P);  // R / m
 const V rv= vsplat<P>(h), rq= vsplat<P>(shoup_q<P>(h));
 for (int k= k0; k < k1; k+= 8, t+= 32) {
  const V w= vload<P>(t), wq= vload<P>(t + 8);
  V f[8];
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) f[i]= vlow<P>(vload<P>(p + 8 * (k + i)));
  transpose8(f);
#pragma GCC unroll 4
  for (int i= 4; i < 8; ++i) f[i]= vshoupl<P>(f[i], w, wq);
  for (int sg= 0; sg < 2; ++sg) {
   const int o= sg * 8 * pair_gap(odd);
   V g[4], z[4], y[8], r[8];
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) {
    g[i]= vcanon<P>(vshoups<P>(sg ? vdiff<P>(f[i], f[i + 4]) : vplus<P>(f[i], f[i + 4]), rv, rq));
    z[i]= vcanon<P>(vshoupl<P>(g[i], w, wq)), z[i]= sg ? _mm256_sub_epi32(vsplat<P>(P), z[i]) : z[i];
   }
   load_pairs<P>(q + o, k, odd, y);
   negate_odd<P>(y);
#pragma GCC unroll 8
   for (int d= 0; d < 8; ++d) {
    sum64 v;
#pragma GCC unroll 4
    for (int i= 0; i < 4; ++i) v.add(2 * i <= d ? g[i] : z[i], y[(d - 2 * i) & 7]);
    r[d]= v.template reduce<P>();
   }
   transpose8(r);
#pragma GCC unroll 8
   for (int i= 0; i < 8; ++i) vstore<P>(dst + o + 8 * pair_leaf(k + i, odd), r[i]);
  }
 }
}

// 以下、1 点ごとの値まで下ろす変換 (dft と idft)。葉 (x^8 - w の余り) まで下ろしたあと、葉の中の長さ 8 の DFT を回す。
// 8 個の葉を転置して、葉 1 つを 1 レーンに置く。葉 k の評価点は z ω_8^t (t = 0, ..., 7)、z = ω^{rev(k)} (ω は 1 の原始 8 m 乗根)。
// rev(8 q + r) = rev(8 q) + rev(r) なので、表には先頭の 8 個 ω^{rev(r)} と、8 個ごとの ω^{rev(8 q)} だけを持つ (Montgomery)。
template <unsigned P> struct root_tables {
 static inline thread_local u32* t[2][26]= {};
};
template <unsigned P> const u32* root_table(int m, bool inv) {
 const int e= __builtin_ctz(unsigned(m));
 u32*& tb= root_tables<P>::t[inv][e];
 if (!tb) {
  tb= table_alloc(8 + m / 8);
  const u64 s= u64(P - 1) / (8u * unsigned(m));
  const u32 om= spow<P>(groot<P>(), inv ? P - 1 - s : s);
  std::vector<u32> z(m);
  z[0]= mc<P>::r;
  int n= 1;
  if (e & 1) z[1]= smul<P>(mc<P>::r, smont<P>(spow<P>(om, u64(m / 2)))), n= 2;
  for (int g= m >> (e & 1 ? 3 : 2); n < m; n*= 4, g>>= 2) {
   const u32 r= smont<P>(spow<P>(om, u64(g)));
   for (int i= n; i < 4 * n; ++i) z[i]= smul<P>(z[i - n], r);
  }
  std::copy(z.begin(), z.begin() + 8, tb);
  for (int q= 0; q < m / 8; ++q) tb[8 + q]= z[8 * q];
 }
 return tb;
}
// 葉 m 個を 1 点ごとの値にする (inv なら逆。1 / (8 m) も掛ける)。
template <unsigned P, bool inv> void leaf_dft(u32* d, int m) {
 const u32* t= root_table<P>(m, inv);
 const u32 g8= spow<P>(groot<P>(), inv ? P - 1 - u64(P - 1) / 8 : u64(P - 1) / 8);
 const V E= vsplat<P>(smont<P>(g8)), I= vsplat<P>(smont<P>(u32(u64(g8) * g8 % P)));
 const V c= vsplat<P>(smont<P>(inv_n_scalar<P>(8 * m))), z0= vload<P>(t);
 for (int q= 0; q < m / 8; ++q, d+= 64) {
  // 1 段目 (x^4 ∓ z^4)、2 段目 (x^2 ∓ z^2 と x^2 ∓ i z^2)、3 段目 (±z、±i z、±ω_8 z、±ω_8^3 z) の倍率。
  V z[4], r[2];
  z[0]= vmuls<P>(z0, vsplat<P>(t[8 + q])), z[1]= vmuls<P>(z[0], I), z[2]= vmuls<P>(z[0], E), z[3]= vmuls<P>(z[1], E);
  r[0]= vmul<P>(z[0], z[0]), r[1]= vmuls<P>(r[0], I);
  const V s= vcanon<P>(vmul<P>(r[0], r[0]));
  r[0]= vcanon<P>(r[0]), r[1]= vcanon<P>(r[1]);
#pragma GCC unroll 4
  for (int i= 0; i < 4; ++i) z[i]= vcanon<P>(inv ? vmuls<P>(z[i], c) : z[i]);
  V x[8];
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) x[i]= vload<P>(d + 8 * i);
  auto fwd= [](V& a, V& b, V w) {
   const V y= vmul<P>(b, w);
   b= vlow<P>(vdiff<P>(a, y)), a= vlow<P>(vplus<P>(a, y));
  };
  auto bwd= [](V& a, V& b, V w) {
   const V y= vdiff<P>(a, b);
   a= vlow<P>(vplus<P>(a, b)), b= vmul<P>(y, w);
  };
  if constexpr (!inv) {
   transpose8(x);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) fwd(x[i], x[i + 4], s);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) fwd(x[i + (i & 2)], x[i + (i & 2) + 2], r[i >> 1]);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) fwd(x[2 * i], x[2 * i + 1], z[i]);
  } else {
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) bwd(x[2 * i], x[2 * i + 1], z[i]), x[2 * i]= vmuls<P>(x[2 * i], c);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) bwd(x[i + (i & 2)], x[i + (i & 2) + 2], r[i >> 1]);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) bwd(x[i], x[i + 4], s);
   transpose8(x);
  }
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) vstore<P>(d + 8 * i, x[i]);
 }
}

// 作業の配列。前半を a、後半を b の変換に使う。小さい畳み込みを何度も呼ぶ道具のために残し、どの素数の畳み込みも同じ領域を使う。
// 長さが 2^14 を超えたら最初から 2 MB 取り、huge page に載せる。
inline u32* conv_work(int l) {
 static thread_local abuf w;
 if (w.n < 2 * l) w.assign(l <= (1 << 14) ? 2 * l : std::max(2 * l, 1 << 19));
 return w.p;
}

// 畳み込みの入口。
template <unsigned P> void convolve_entry(const ZMod<P>* a, int n, const ZMod<P>* b, int m_, int lo, int hi, ZMod<P>* out) {
 // 巡回の長さは L >= max(hi, n + m - 1 - lo) でよい。
 const int need= std::max(hi, n + m_ - 1 - lo);
 int l= 1;
 while (l < need) l<<= 1;
 if (std::min(n, m_) >= 60 && l >= 128 && (P - 1) % unsigned(l) == 0) {
  const int mv= l >> 3;
  const bool square= (a == b && n == m_);
  u32* fa= conv_work(l);
  u32* fb= fa + l;
  std::copy(reinterpret_cast<const u32*>(a), reinterpret_cast<const u32*>(a) + n, fa), std::fill(fa + n, fa + l, 0);
  if (!square) std::copy(reinterpret_cast<const u32*>(b), reinterpret_cast<const u32*>(b) + m_, fb), std::fill(fb + m_, fb + l, 0);
  // 葉の積が R^{-1} を 1 回付け、残りの逆の段が m 倍するので、R / m を掛ける (8 R / l)。
  const u32 c= u32(u64(mc<P>::r) * inv_n_scalar<P>(l) % P);
  const u32 c8= u32(u64(c) * 8 % P);
  rec<P>(fa, fb, mv, mv, 0, square, vsplat<P>(c8), vsplat<P>(shoup_q<P>(c8)));
  std::copy(fa + lo, fa + hi, reinterpret_cast<u32*>(out));
  return;
 }
 Naive::convolve_range(a, n, b, m_, lo, hi, out);
}
}  // namespace neo_ntt_avx2_internal

// ntt.hpp が使う口。
namespace ntt_internal {
static_assert(sizeof(ZMod<998244353>) == 4 && alignof(ZMod<998244353>) == 4, "AVX2 の実装は ZMod を u32 として読む");

template <unsigned P> void dft_impl(ZMod<P>* a, int n) {
 if (n <= 1) return;
 assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
 u32* d= reinterpret_cast<u32*>(a);
 neo_ntt_avx2_internal::to_mont<P>(d, n);
 neo_ntt_avx2_internal::dft_stages<P>(d, n);
 neo_ntt_avx2_internal::from_mont<P>(d, n);
}

// DIT。dft の逆。段ごとの 1/4 は掛けず、最後に 1/n を掛けながらふつうの値に戻す。
template <unsigned P> void idft_impl(ZMod<P>* a, int n) {
 if (n <= 1) return;
 assert((n & (n - 1)) == 0 && (P - 1) % unsigned(n) == 0);
 u32* d= reinterpret_cast<u32*>(a);
 neo_ntt_avx2_internal::to_mont<P>(d, n);
 neo_ntt_avx2_internal::idft_stages<P>(d, n);
 neo_ntt_avx2_internal::scale_by<P>(d, n, neo_ntt_avx2_internal::inv_n_scalar<P>(n));
}

// a[0..n) は長さ n の変換。係数に戻して 0 を詰め、長さ 2n の変換を a[0..2n) に作る (素直な形。変換の使い回しは、4 進の並びでは散らす手間が勝つので作っていない)。
// 途中は Montgomery のまま持つ: 逆変換の段のあとに Montgomery の 1/n を掛けて係数の表現にし、0 を詰めて順変換の段を回す。
template <unsigned P> void dft_doubling_impl(ZMod<P>* a, int n) {
 std::vector<ZMod<P>> c(a, a + n);
 u32* cd= reinterpret_cast<u32*>(c.data());
 neo_ntt_avx2_internal::to_mont<P>(cd, n);
 neo_ntt_avx2_internal::idft_stages<P>(cd, n);
 neo_ntt_avx2_internal::scale_by<P>(cd, n, neo_ntt_avx2_internal::smont<P>(neo_ntt_avx2_internal::inv_n_scalar<P>(n)));
 std::fill(a, a + 2 * n, ZMod<P>());
 std::copy(c.begin(), c.end(), a);
 u32* d= reinterpret_cast<u32*>(a);
 neo_ntt_avx2_internal::dft_stages<P>(d, 2 * n);
 neo_ntt_avx2_internal::from_mont<P>(d, 2 * n);
}

// 畳み込み。Ntt::convolve_range が、最小の長さと法の条件を確かめてから呼ぶ。
template <unsigned P> void conv_kernel(const ZMod<P>* a, int n, const ZMod<P>* b, int m, int lo, int hi, ZMod<P>* out) {
 neo_ntt_avx2_internal::convolve_entry<P>(a, n, b, m, lo, hi, out);
}

// 変換した値 (NttTransform) を作る・掛ける・足す・戻す口。段の順と並びは rec と同じで、値をふつうの表現のまま持つ。
template <unsigned P> void forward_impl(const ZMod<P>* a, int n, int l, NttTransform<ZMod<P>>& t) {
 assert(128 <= l && (l & (l - 1)) == 0 && (P - 1) % unsigned(l) == 0 && 1 <= n && n <= l);
 if (int(t.data.size()) < l) t.data.resize(l);
 u32* d= reinterpret_cast<u32*>(t.data.data());
 const u32* src= reinterpret_cast<const u32*>(a);
 std::copy(src, src + n, d);
 std::fill(d + n, d + l, 0);
 t.len= l;
 neo_ntt_avx2_internal::fwd_full<P>(d, l >> 3, l >> 3);
}

template <unsigned P> void pointwise_mul_impl(NttTransform<ZMod<P>>& dst, const NttTransform<ZMod<P>>& a, const NttTransform<ZMod<P>>& b) {
 assert(a.len == b.len && a.len >= 128);
 const int l= a.len;
 if (int(dst.data.size()) < l) dst.data.resize(l);
 u32* dd= reinterpret_cast<u32*>(dst.data.data());
 neo_ntt_avx2_internal::leaf_mul<P, false>(dd, reinterpret_cast<const u32*>(a.data.data()), reinterpret_cast<const u32*>(b.data.data()), l >> 3, 1);
 dst.len= l;
}

template <unsigned P> void pointwise_mul_add_impl(NttTransform<ZMod<P>>& dst, const NttTransform<ZMod<P>>& a, const NttTransform<ZMod<P>>& b) {
 assert(dst.len == a.len && a.len == b.len && dst.len >= 128);
 neo_ntt_avx2_internal::leaf_mul<P, true>(reinterpret_cast<u32*>(dst.data.data()), reinterpret_cast<const u32*>(a.data.data()), reinterpret_cast<const u32*>(b.data.data()), a.len >> 3, 1);
}

template <unsigned P> void pointwise_add_impl(NttTransform<ZMod<P>>& dst, const NttTransform<ZMod<P>>& a) {
 assert(dst.len == a.len && dst.len >= 128);
 neo_ntt_avx2_internal::leaf_add<P>(reinterpret_cast<u32*>(dst.data.data()), reinterpret_cast<const u32*>(a.data.data()), a.len >> 3);
}

template <unsigned P> void fwd_raw(ZMod<P>* a, int l, int pad= 0) { neo_ntt_avx2_internal::fwd_full<P>(reinterpret_cast<u32*>(a), l >> 3, l >> 3, pad >> 3); }
template <unsigned P> void inv_raw(ZMod<P>* a, int l, int pad= 0) { neo_ntt_avx2_internal::inv_full<P>(reinterpret_cast<u32*>(a), l >> 3, l >> 3, pad >> 3); }
template <unsigned P> void dft_new(ZMod<P>* a, int n) {
 u32* d= reinterpret_cast<u32*>(a);
 neo_ntt_avx2_internal::fwd_full<P>(d, n >> 3, n >> 3);
 neo_ntt_avx2_internal::leaf_dft<P, false>(d, n >> 3);
}
template <unsigned P> void idft_new(ZMod<P>* a, int n) {
 u32* d= reinterpret_cast<u32*>(a);
 neo_ntt_avx2_internal::leaf_dft<P, true>(d, n >> 3);
 neo_ntt_avx2_internal::inv_full<P>(d, n >> 3, n >> 3);
}
template <bool add, unsigned P> void mul_raw(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) {
 neo_ntt_avx2_internal::leaf_mul<P, add>(reinterpret_cast<u32*>(dst), reinterpret_cast<const u32*>(a), reinterpret_cast<const u32*>(b), l >> 3, neo_ntt_avx2_internal::inv_n_scalar<P>(l >> 3));
}
// a を順変換し (a に残す)、dst に a(x) a(-x) の偶数次の部分の変換を作る。
template <unsigned P> void fwd_graeffe_raw(ZMod<P>* dst, ZMod<P>* a, int l, int pad) {
 u32 *d= reinterpret_cast<u32*>(dst), *x= reinterpret_cast<u32*>(a);
 const int m= l >> 3;
 neo_ntt_avx2_internal::fwd_full<P>(x, m, m, pad >> 3, 0, [&](int B, int nv) { neo_ntt_avx2_internal::graeffe<P, 0, true>(d, x, x, m, B / 2, (B + nv) / 2); });
}
// dst = p(x^2) q(-x) の係数。
template <unsigned P> void inv_graeffe_up_raw(ZMod<P>* dst, const ZMod<P>* p, const ZMod<P>* q, int l, int pad) {
 u32* d= reinterpret_cast<u32*>(dst);
 const u32 *a= reinterpret_cast<const u32*>(p), *b= reinterpret_cast<const u32*>(q);
 const int m= l >> 3;
 neo_ntt_avx2_internal::inv_full<P>(d, m, m, pad >> 3, 0, [&](int B, int nv) { neo_ntt_avx2_internal::graeffe_up<P>(d, a, b, m, B / 2, (B + nv) / 2); });
}
template <int par, unsigned P> void graeffe_raw(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) {
 u32* d= reinterpret_cast<u32*>(dst);
 const u32 *x= reinterpret_cast<const u32*>(a), *y= reinterpret_cast<const u32*>(b);
 if (a == b && par == 0) neo_ntt_avx2_internal::graeffe<P, 0, true>(d, x, x, l >> 3, 0, l >> 4);
 else neo_ntt_avx2_internal::graeffe<P, par, false>(d, x, y, l >> 3, 0, l >> 4);
}
template <unsigned P> void graeffe_up_raw(ZMod<P>* dst, const ZMod<P>* p, const ZMod<P>* q, int l) {
 neo_ntt_avx2_internal::graeffe_up<P>(reinterpret_cast<u32*>(dst), reinterpret_cast<const u32*>(p), reinterpret_cast<const u32*>(q), l >> 3, 0, l >> 4);
}

template <unsigned P> void inverse_impl(const NttTransform<ZMod<P>>& t, ZMod<P>* out) {
 assert(t.len >= 128);
 const int l= t.len, m= l >> 3;
 std::copy(t.data.begin(), t.data.begin() + l, out);
 u32* d= reinterpret_cast<u32*>(out);
 neo_ntt_avx2_internal::inv_full<P>(d, m, m);
 // 逆変換の段は 8/l 倍の係数を残すので、1/m (l = 8m) を掛けて積の変換を係数に戻す。
 neo_ntt_avx2_internal::scale_shoup<P>(d, l, neo_ntt_avx2_internal::inv_n_scalar<P>(m));
}
}  // namespace ntt_internal

#if defined(NEO_NTT_AVX2_PUSHED)
#pragma GCC pop_options
#undef NEO_NTT_AVX2_PUSHED
#endif
