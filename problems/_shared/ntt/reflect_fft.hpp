#pragma once
// gen740 の Reflect (2026-12-28 の論文 "A Complex FFT with Leading Coefficient 7/3 under Unit-Cost
// Fused Multiply-Add") の形の複素 FFT の核 (比較用)。
// 複素 FFT を実部と虚部の 2 本の実 FFT に分け、式 (12) で戻す。2 本の実 FFT は同じ角度の回転を使うので、
// 同じ角度の 2 つの回転の和と差を、中間の値 (d) を共有して作る (式 (13))。
// 実 FFT U は split-radix (共役対) で、奇数の 2 本の部分列の変換を対の変換 V としてまとめて行い、
// V の merge でも式 (13) を使う。U の merge は足し引きだけ (回転は V の中で終える)。
// 変換は巡回畳み込み (x^R - 1) の R 点 DFT (R は 2 の冪) で、配列は SoA (re と im を別の配列) に置く。
// 逆変換は前方変換の共役 (conj(T(conj(x))) / R) で行い、実数列の逆変換は R/2 点の複素逆変換に落とす。
// 畳み込みは complex_fft.hpp と同じく、入力を乱数の等比数列でひねり、符号つきの桁に分けて行う。

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <type_traits>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/naive.hpp"
#include "neo/base/core/nt/inv64.hpp"
#include "neo/base/core/nt/inv_gcd.hpp"
#include "neo/base/core/util/mmap_alloc.hpp"
#include "neo/base/core/util/simd.hpp"
#include "neo/base/core/util/splitmix64.hpp"

namespace reflect_internal {
using u32 = unsigned;
using u64 = unsigned long long;
using i64 = long long;

constexpr int MAX_BITS= 21;
constexpr int MAX_LEN= 1 << 21;
constexpr int MOD_SINGLE= 1 << 20;
constexpr int U64_SINGLE= 1 << 17;
constexpr int NAIVE_MIN= 200;
constexpr long long NAIVE_TERMS= 1 << 22;

// 角度 2π e / 2^bits の cos と sin。complex_fft.hpp と同じく、1024 ごとの表とテイラー展開で求める。
constexpr int ROOT_N= 2048;
struct RootTable {
 double c[ROOT_N], s[ROOT_N];
};
inline RootTable make_root_table() {
 RootTable t{};
 for (int i= 0; i < ROOT_N; ++i) {
  const double a= 2.0 * std::numbers::pi * i / ROOT_N;
  t.c[i]= std::cos(a), t.s[i]= std::sin(a);
 }
 return t;
}
inline const RootTable RT= make_root_table();

[[gnu::always_inline]] inline void root_pow(int bits, u32 e, double& cr, double& ci) {
 const u32 k= e << (MAX_BITS - bits);
 const int idx= int(k >> 10);
 const double x= double(k & 1023u) * (2.0 * std::numbers::pi / double(1 << MAX_BITS));
 const double x2= x * x;
 const double tr= 1.0 + x2 * (-0.5 + x2 * (1.0 / 24.0));
 const double ti= x * (1.0 + x2 * (-1.0 / 6.0 + x2 * (1.0 / 120.0)));
 cr= RT.c[idx] * tr - RT.s[idx] * ti;
 ci= RT.c[idx] * ti + RT.s[idx] * tr;
}

// 2π j / N の表 (j = 0..N/2)。stride を掛けた添字で、長さ n の変換の角度 2π j / n = 2π (j·N/n) / N を引く。
struct Ws {
 double* p;
 size_t pos= 0;
 size_t cap= ~size_t(0);
 [[gnu::always_inline]] inline double* alloc(size_t n) {
  assert(pos + n <= cap);
  double* r= p + pos;
  pos+= n;
  return r;
 }
};

// 1 MB 以上の作業の配列は 2 MB 境界の mmap に置いて huge page を頼む (complex_fft.hpp と同じ)。
using Vec= std::vector<double, alloc_internal::MmapAllocNoInit<double, std::size_t(1) << 20>>;
using vd= __m256d;
[[gnu::always_inline]] inline vd vload(const double* p) { return _mm256_loadu_pd(p); }
[[gnu::always_inline]] inline void vstore(double* p, vd v) { _mm256_storeu_pd(p, v); }
[[gnu::always_inline]] inline vd vrev(vd a) { return _mm256_permute4x64_pd(a, 0x1B); }

// x[0..2m) の偶数番目だけを取り出して e[0..m) に写す (4 レーンの deinterleave)。
[[gnu::always_inline]] inline void copy_even2(const double* x, double* e, int m) {
 int j= 0;
 for (; j + 4 <= m; j+= 4) {
  const vd a= vload(x + 2 * j), b= vload(x + 2 * j + 4);
  const vd al= _mm256_permute4x64_pd(a, 0xD8), bl= _mm256_permute4x64_pd(b, 0xD8);
  vstore(e + j, _mm256_permute2f128_pd(al, bl, 0x20));
 }
 for (; j < m; ++j) e[j]= x[2 * j];
}
// x[0..4r) の奇数番目を 2 本に分ける: p[j] = x[4j+1]、q[j] = x[4j-1] (j >= 1)、q[0] = x[4r-1]。
[[gnu::always_inline]] inline void split_odd4(const double* x, double* p, double* q, int r) {
 q[0]= x[4 * r - 1];
 int j= 0;
 for (; j + 4 <= r - 1; j+= 4) {
  const vd y0= vload(x + 4 * j), y1= vload(x + 4 * j + 4), y2= vload(x + 4 * j + 8), y3= vload(x + 4 * j + 12);
  const vd h01= _mm256_unpackhi_pd(y0, y1), h23= _mm256_unpackhi_pd(y2, y3);
  const vd o1= _mm256_permute2f128_pd(h01, h23, 0x20);
  const vd o3= _mm256_permute2f128_pd(h01, h23, 0x31);
  vstore(p + j, o1);
  vstore(q + j + 1, o3);
 }
 for (; j < r; ++j) {
  p[j]= x[4 * j + 1];
  if (j >= 1) q[j]= x[4 * j - 1];
 }
}

#ifdef NEO_FFT_MEASURE
inline double measure_max_err= 0.0;
#endif
inline int ceil_pow2(int need) {
 int r= 8;
 while (r < need) r<<= 1;
 return r;
}

// 長さ 2^k の変換の角度 2π j / 2^k の表 (j = 0..2^{k-3}+3): c = cos、t = tan、ht = cos/tan。
// 長さ 2^bits (bits >= 12) の表は、2048 ごとの正確な表 RT に小さい角 2π b / 2^bits の
// テイラー展開を掛けて 4 つずつ作る (漸化式のずれを溜めない)。
inline void build_level_table(double* tc, double* tt, double* th, int bits, int cnt) {
 if (bits < 12) {
  for (int j= 0; j < cnt; ++j) {
   double c, s;
   root_pow(bits, u32(j), c, s);
   tc[j]= c;
   tt[j]= s / c;
   th[j]= j == 0 ? 0.0 : (c * c) / s;
  }
  return;
 }
 const int blk= 1 << (bits - 10);
 const double step= 2.0 * std::numbers::pi / double(1 << bits);
 const vd vstep4= _mm256_set1_pd(4.0 * step);
 const vd vc24= _mm256_set1_pd(1.0 / 24.0), vc05= _mm256_set1_pd(-0.5);
 const vd vc120= _mm256_set1_pd(1.0 / 120.0), vc16= _mm256_set1_pd(-1.0 / 6.0), vone= _mm256_set1_pd(1.0);
 for (int a= 0, j0= 0; j0 < cnt; ++a, j0+= blk) {
  const int ridx= (2 * a) & (ROOT_N - 1);
  const vd vCa= _mm256_set1_pd(RT.c[ridx]), vSa= _mm256_set1_pd(RT.s[ridx]);
  const int lim= std::min(blk, cnt - j0);
  vd vx= _mm256_set_pd(3.0 * step, 2.0 * step, 1.0 * step, 0.0);
  int b= 0;
  for (; b + 4 <= lim; b+= 4) {
   const vd x2= _mm256_mul_pd(vx, vx);
   const vd x4= _mm256_mul_pd(x2, x2);
   const vd cx= _mm256_fmadd_pd(x4, vc24, _mm256_fmadd_pd(x2, vc05, vone));
   const vd sx= _mm256_mul_pd(vx, _mm256_fmadd_pd(x2, _mm256_fmadd_pd(x2, vc120, vc16), vone));
   const vd c= _mm256_fnmadd_pd(vSa, sx, _mm256_mul_pd(vCa, cx));
   const vd s= _mm256_fmadd_pd(vSa, cx, _mm256_mul_pd(vCa, sx));
   vstore(tc + j0 + b, c);
   vstore(tt + j0 + b, _mm256_div_pd(s, c));
   vstore(th + j0 + b, _mm256_div_pd(_mm256_mul_pd(c, c), s));
   vx= _mm256_add_pd(vx, vstep4);
  }
  for (; b < lim; ++b) {
   double c, s;
   root_pow(bits, u32(j0 + b), c, s);
   tc[j0 + b]= c;
   tt[j0 + b]= s / c;
   th[j0 + b]= (c * c) / s;
  }
 }
}

// 長さごとの角度の表。レベル k は長さ 2^k の変換の角度 2π j / 2^k (j = 0..2^{k-3}+3)。
struct TrigSet {
 std::unique_ptr<double[]> pool;
 const double* c[MAX_BITS + 1];
 const double* t[MAX_BITS + 1];
 const double* ht[MAX_BITS + 1];
 void build(int bits) {
  size_t total= 0;
  for (int k= 0; k <= bits; ++k) total += 3 * (size_t)((k >= 3 ? (1 << (k - 3)) : 0) + 4);
  pool.reset(new double[total]);
  double* p= pool.get();
  for (int k= 0; k <= bits; ++k) {
   const int cnt= (k >= 3 ? (1 << (k - 3)) : 0) + 4;
   c[k]= p, p+= cnt;
   t[k]= p, p+= cnt;
   ht[k]= p, p+= cnt;
   if (k >= 3) build_level_table(const_cast<double*>(c[k]), const_cast<double*>(t[k]), const_cast<double*>(ht[k]), k, cnt);
   else
    for (int j= 0; j < cnt; ++j) const_cast<double*>(c[k])[j]= 1.0, const_cast<double*>(t[k])[j]= 0.0,
                                                const_cast<double*>(ht[k])[j]= 0.0;
  }
 }
};

// 式 (13) (標量): |t| < 0.5 のときは桁落ちを避けて直接 2 つの回転を作る。
[[gnu::always_inline]] inline void rot_pair(double x1, double y1, double x2, double y2, double h, double sn,
                                            double& Sx, double& Sy, double& Dx, double& Dy) {
 const double t= sn / h;
 if (!(std::fabs(t) >= 0.5)) {
  const double p1= h * (x1 + t * y1), q1= h * (y1 - t * x1);
  const double p2= h * (x2 + t * y2), q2= h * (y2 - t * x2);
  Sx= p1 + p2, Dx= p1 - p2;
  Sy= q1 + q2, Dy= q1 - q2;
  return;
 }
 const double ht= h / t;
 const double cc= 1.0 + t * t;
 const double p1= x1 + t * y1;
 const double q2= y2 - t * x2;
 const double d= p1 - t * q2;
 const double Dp= d - cc * x2;
 const double tDq= d - cc * x1;
 Dx= h * Dp;
 Dy= ht * tDq;
 Sx= h * (2.0 * p1 - Dp);
 Sy= (2.0 * h) * q2 + ht * tDq;
}

// 式 (13) の 4 レーン版 (|t| >= 0.5)。
[[gnu::always_inline]] inline void rot_pair_v(vd x1, vd y1, vd x2, vd y2, vd h, vd t, vd ht,
                                              vd& Sx, vd& Sy, vd& Dx, vd& Dy) {
 const vd cc= _mm256_fmadd_pd(t, t, _mm256_set1_pd(1.0));
 const vd p1= _mm256_fmadd_pd(t, y1, x1);
 const vd q2= _mm256_fnmadd_pd(t, x2, y2);
 const vd d= _mm256_fnmadd_pd(t, q2, p1);
 const vd Dp= _mm256_fnmadd_pd(cc, x2, d);
 const vd tDq= _mm256_fnmadd_pd(cc, x1, d);
 Dx= _mm256_mul_pd(h, Dp);
 const vd htd= _mm256_mul_pd(ht, tDq);
 Dy= htd;
 Sx= _mm256_mul_pd(h, _mm256_sub_pd(_mm256_add_pd(p1, p1), Dp));
 Sy= _mm256_fmadd_pd(_mm256_add_pd(h, h), q2, htd);
}

// 共有を使わない 4 レーン版: 回転 R(x,y) = h (x + t y, y - t x) = (x c + y s, y c - x s) (s = h t)。
[[gnu::always_inline]] inline void rot_direct_v(vd x1, vd y1, vd x2, vd y2, vd c, vd s,
                                                vd& Sx, vd& Sy, vd& Dx, vd& Dy) {
 const vd p1= _mm256_fmadd_pd(x1, c, _mm256_mul_pd(y1, s));
 const vd q1= _mm256_fnmadd_pd(x1, s, _mm256_mul_pd(y1, c));
 const vd p2= _mm256_fmadd_pd(x2, c, _mm256_mul_pd(y2, s));
 const vd q2= _mm256_fnmadd_pd(x2, s, _mm256_mul_pd(y2, c));
 Sx= _mm256_add_pd(p1, p2);
 Dx= _mm256_sub_pd(p1, p2);
 Sy= _mm256_add_pd(q1, q2);
 Dy= _mm256_sub_pd(q1, q2);
}

// 入力の部分列を、元の配列の (base + step*j) mod n で表す。偶数番目・奇数番目の取り出しを写しにせず
// 添字で辿るので、再帰の各段で配列を写さない。添字は元の配列の長さの mask (2^K - 1) で丸める。
struct Seq {
 const double* p;
 u32 base, step, mask;
 [[gnu::always_inline]] inline double at(int j) const { return p[(base + step * u32(j)) & mask]; }
};
[[gnu::always_inline]] inline Seq seq_even(Seq s) { return {s.p, s.base, s.step << 1, s.mask}; }
[[gnu::always_inline]] inline Seq seq_p(Seq s) { return {s.p, s.base + s.step, s.step << 2, s.mask}; }
[[gnu::always_inline]] inline Seq seq_q(Seq s) { return {s.p, s.base - s.step, s.step << 2, s.mask}; }

void u_real_seq(const Seq& s, int bits, double* Hr, double* Hi, Ws& ws, const TrigSet& T);
void v_bc_seq(const Seq& p, const Seq& q, int bits, double* Br, double* Bi, double* Cr, double* Ci, Ws& ws,
              const TrigSet& T);
void r_cplx(const double* ar, const double* ai, int bits, double* Xr, double* Xi, Ws& ws, const TrigSet& T);

// 小さいサイズの葉 (n <= 2^LEAF_BITS) を、同じ算法のまま再帰をテンプレートで開いて計算する。
// 関数呼び出しと Ws の管理を省き、添字が定数になるのでループが展開される。
constexpr int LEAF_BITS= 6;
constexpr int LEAF_WS= 1 << (LEAF_BITS + 5);
template <int B> [[gnu::always_inline]] inline void u_leaf(const Seq& xs, double* Hr, double* Hi, double*& sp,
                                                           const TrigSet& T);
template <int B> [[gnu::always_inline]] inline void v_leaf(const Seq& p, const Seq& q, double* Br, double* Bi,
                                                           double* Cr, double* Ci, double*& sp, const TrigSet& T);

template <int B> [[gnu::always_inline]] inline void u_leaf(const Seq& xs, double* Hr, double* Hi, double*& sp,
                                                           const TrigSet& T) {
 constexpr int n= 1 << B;
 if constexpr (B == 0) {
  Hr[0]= xs.at(0), Hi[0]= 0.0;
  return;
 } else if constexpr (B == 1) {
  const double x0= xs.at(0), x1= xs.at(1);
  Hr[0]= x0 + x1, Hi[0]= 0.0;
  Hr[1]= x0 - x1, Hi[1]= 0.0;
  return;
 } else {
  double* const entry= sp;
  constexpr int r= n >> 2, eh= r + 1, vh= r / 2 + 1;
  double* Er= sp;
  sp+= eh;
  double* Ei= sp;
  sp+= eh;
  u_leaf<B - 1>(seq_even(xs), Er, Ei, sp, T);
  double* Br= sp;
  sp+= vh;
  double* Bi= sp;
  sp+= vh;
  double* Cr= sp;
  sp+= vh;
  double* Ci= sp;
  sp+= vh;
  v_leaf<B - 2>(seq_p(xs), seq_q(xs), Br, Bi, Cr, Ci, sp, T);
  const double* tc= T.c[B], *tt= T.t[B];
  Hr[0]= Er[0] + Br[0], Hi[0]= 0.0;
  Hr[2 * r]= Er[0] - Br[0], Hi[2 * r]= 0.0;
  Hr[r]= Er[r], Hi[r]= Cr[0];
  constexpr int jend= r / 2;
  int j= 1;
  for (; j + 3 <= jend; j+= 4) {
   const vd br= vload(Br + j), bi= vload(Bi + j), cr= vload(Cr + j), ci= vload(Ci + j);
   const vd er= vload(Er + j), ei= vload(Ei + j);
   const vd erj= vrev(vload(Er + r - j - 3)), eij= vrev(vload(Ei + r - j - 3));
   const vd c= vload(tc + j), t= vload(tt + j);
   const vd p1= _mm256_fnmadd_pd(t, ci, br);
   const vd p2= _mm256_fmadd_pd(t, cr, bi);
   const vd q1n= _mm256_fmadd_pd(t, br, ci);
   const vd q2= _mm256_fnmadd_pd(t, bi, cr);
   vstore(Hr + j, _mm256_fmadd_pd(c, p1, er));
   vstore(Hi + j, _mm256_fmadd_pd(c, p2, ei));
   vstore(Hr + j + r, _mm256_fnmadd_pd(c, q1n, erj));
   vstore(Hi + j + r, _mm256_fmsub_pd(c, q2, eij));
   vstore(Hr + 2 * r - j - 3, vrev(_mm256_fnmadd_pd(c, p1, er)));
   vstore(Hi + 2 * r - j - 3, vrev(_mm256_fmsub_pd(c, p2, ei)));
   vstore(Hr + r - j - 3, vrev(_mm256_fmadd_pd(c, q1n, erj)));
   vstore(Hi + r - j - 3, vrev(_mm256_fmadd_pd(c, q2, eij)));
  }
  for (; j <= jend; ++j) {
   const double c= tc[j], t= tt[j];
   const double p1= Br[j] - t * Ci[j], p2= Bi[j] + t * Cr[j];
   const double q1n= Ci[j] + t * Br[j], q2= Cr[j] - t * Bi[j];
   const double er= Er[j], ei= Ei[j], erj= Er[r - j], eij= -Ei[r - j];
   Hr[j]= er + c * p1, Hi[j]= ei + c * p2;
   Hr[j + r]= erj - c * q1n, Hi[j + r]= c * q2 + eij;
   Hr[2 * r - j]= er - c * p1, Hi[2 * r - j]= c * p2 - ei;
   Hr[r - j]= Er[r - j] + c * q1n, Hi[r - j]= Ei[r - j] + c * q2;
  }
  sp= entry;
 }
}

template <int B> [[gnu::always_inline]] inline void v_leaf(const Seq& p, const Seq& q, double* Br, double* Bi,
                                                           double* Cr, double* Ci, double*& sp, const TrigSet& T) {
 constexpr int r= 1 << B;
 if constexpr (B == 0) {
  const double p0= p.at(0), q0= q.at(0);
  Br[0]= p0 + q0, Bi[0]= 0.0;
  Cr[0]= p0 - q0, Ci[0]= 0.0;
  return;
 } else if constexpr (B == 1) {
  const double p0= p.at(0), p1= p.at(1), q0= q.at(0), q1= q.at(1);
  const double d0= p0 + p1, d1= p0 - p1;
  const double g0= q0 + q1, g1= q0 - q1;
  Br[0]= d0 + g0, Bi[0]= 0.0, Br[1]= d1 + g1, Bi[1]= 0.0;
  Cr[0]= d0 - g0, Ci[0]= 0.0, Cr[1]= d1 - g1, Ci[1]= 0.0;
  return;
 } else {
  double* const entry= sp;
  constexpr int s= r >> 2, uh= s + 1, vh= s / 2 + 1;
  double* per= sp;
  sp+= uh;
  double* pei= sp;
  sp+= uh;
  double* bpr= sp;
  sp+= vh;
  double* bpi= sp;
  sp+= vh;
  double* cpr= sp;
  sp+= vh;
  double* cpi= sp;
  sp+= vh;
  u_leaf<B - 1>(seq_even(p), per, pei, sp, T);
  v_leaf<B - 2>(seq_p(p), seq_q(p), bpr, bpi, cpr, cpi, sp, T);
  double* qer= sp;
  sp+= uh;
  double* qei= sp;
  sp+= uh;
  double* bqr= sp;
  sp+= vh;
  double* bqi= sp;
  sp+= vh;
  double* cqr= sp;
  sp+= vh;
  double* cqi= sp;
  sp+= vh;
  u_leaf<B - 1>(seq_even(q), qer, qei, sp, T);
  v_leaf<B - 2>(seq_p(q), seq_q(q), bqr, bqi, cqr, cqi, sp, T);
  Br[0]= (per[0] + qer[0]) + (bpr[0] + bqr[0]), Bi[0]= 0.0;
  Cr[0]= (per[0] - qer[0]) + (bpr[0] - bqr[0]), Ci[0]= 0.0;
  Br[s]= per[s] + qer[s], Bi[s]= cpr[0] + cqr[0];
  Cr[s]= per[s] - qer[s], Ci[s]= cpr[0] - cqr[0];
  Br[2 * s]= (per[0] + qer[0]) - (bpr[0] + bqr[0]), Bi[2 * s]= 0.0;
  Cr[2 * s]= (per[0] - qer[0]) - (bpr[0] - bqr[0]), Ci[2 * s]= 0.0;
  const double* tc= T.c[B], *tt= T.t[B], *th= T.ht[B];
  const vd vzero= _mm256_setzero_pd();
  auto emit4= [&](int j, vd SpR, vd SqR, vd DpR, vd DqR, vd SpI, vd SqI, vd DpI, vd DqI) {
   const vd epr= _mm256_add_pd(vload(per + j), vload(qer + j));
   const vd epi= _mm256_add_pd(vload(pei + j), vload(qei + j));
   const vd emr= _mm256_sub_pd(vload(per + j), vload(qer + j));
   const vd emi= _mm256_sub_pd(vload(pei + j), vload(qei + j));
   vstore(Br + j, _mm256_add_pd(epr, SpR));
   vstore(Bi + j, _mm256_add_pd(epi, SpI));
   vstore(Cr + j, _mm256_add_pd(emr, DpR));
   vstore(Ci + j, _mm256_add_pd(emi, DpI));
   const vd er2= vrev(vload(per + s - j - 3)), eqr2= vrev(vload(qer + s - j - 3));
   const vd ei2= vrev(vload(pei + s - j - 3)), eqi2= vrev(vload(qei + s - j - 3));
   const vd sr= _mm256_add_pd(er2, eqr2), si= _mm256_sub_pd(vzero, _mm256_add_pd(ei2, eqi2));
   const vd dr= _mm256_sub_pd(er2, eqr2), di= _mm256_sub_pd(vzero, _mm256_sub_pd(ei2, eqi2));
   vstore(Br + j + s, _mm256_add_pd(sr, SqR));
   vstore(Bi + j + s, _mm256_add_pd(si, SqI));
   vstore(Cr + j + s, _mm256_add_pd(dr, DqR));
   vstore(Ci + j + s, _mm256_add_pd(di, DqI));
   vstore(Br + 2 * s - j - 3, vrev(_mm256_sub_pd(epr, SpR)));
   vstore(Bi + 2 * s - j - 3, vrev(_mm256_sub_pd(SpI, epi)));
   vstore(Cr + 2 * s - j - 3, vrev(_mm256_sub_pd(emr, DpR)));
   vstore(Ci + 2 * s - j - 3, vrev(_mm256_sub_pd(DpI, emi)));
   vstore(Br + s - j - 3, vrev(_mm256_sub_pd(sr, SqR)));
   vstore(Bi + s - j - 3, vrev(_mm256_add_pd(_mm256_add_pd(ei2, eqi2), SqI)));
   vstore(Cr + s - j - 3, vrev(_mm256_sub_pd(_mm256_sub_pd(er2, eqr2), DqR)));
   vstore(Ci + s - j - 3, vrev(_mm256_add_pd(_mm256_sub_pd(ei2, eqi2), DqI)));
  };
  constexpr int jend= s / 2;
  constexpr int jcut= int(0.4636476090008061 * double(r) / (2.0 * 3.14159265358979323846));
  int j= 1;
  for (; j + 3 <= jend && j + 3 <= jcut; j+= 4) {
   const vd c= vload(tc + j), t= vload(tt + j);
   const vd sn= _mm256_mul_pd(t, c);
   vd SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
   rot_direct_v(vload(bpr + j), _mm256_sub_pd(vzero, vload(cpi + j)), vload(bqr + j),
                _mm256_sub_pd(vzero, vload(cqi + j)), c, sn, SpR, SqR, DpR, DqR);
   rot_direct_v(vload(bpi + j), vload(cpr + j), vload(bqi + j), vload(cqr + j), c, sn, SpI, SqI, DpI, DqI);
   emit4(j, SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI);
  }
  for (; j <= jend && j <= jcut; ++j) {
   const int i= j;
   double SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
   rot_pair(bpr[i], -cpi[i], bqr[i], -cqi[i], tc[i], tc[i] * tt[i], SpR, SqR, DpR, DqR);
   rot_pair(bpi[i], cpr[i], bqi[i], cqr[i], tc[i], tc[i] * tt[i], SpI, SqI, DpI, DqI);
   const double epr= per[i] + qer[i], epi= pei[i] + qei[i];
   const double emr= per[i] - qer[i], emi= pei[i] - qei[i];
   Br[i]= epr + SpR, Bi[i]= epi + SpI;
   Cr[i]= emr + DpR, Ci[i]= emi + DpI;
   const double er2= per[s - i] + qer[s - i], ei2= -(pei[s - i] + qei[s - i]);
   const double dr2= per[s - i] - qer[s - i], di2= -(pei[s - i] - qei[s - i]);
   Br[i + s]= er2 + SqR, Bi[i + s]= ei2 + SqI;
   Cr[i + s]= dr2 + DqR, Ci[i + s]= di2 + DqI;
   Br[2 * s - i]= epr - SpR, Bi[2 * s - i]= -epi + SpI;
   Cr[2 * s - i]= emr - DpR, Ci[2 * s - i]= -emi + DpI;
   Br[s - i]= per[s - i] + qer[s - i] - SqR, Bi[s - i]= pei[s - i] + qei[s - i] + SqI;
   Cr[s - i]= per[s - i] - qer[s - i] - DqR, Ci[s - i]= pei[s - i] - qei[s - i] + DqI;
  }
  for (; j + 3 <= jend; j+= 4) {
   const vd c= vload(tc + j), t= vload(tt + j), ht= vload(th + j);
   vd SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
   rot_pair_v(vload(bpr + j), _mm256_sub_pd(vzero, vload(cpi + j)), vload(bqr + j),
              _mm256_sub_pd(vzero, vload(cqi + j)), c, t, ht, SpR, SqR, DpR, DqR);
   rot_pair_v(vload(bpi + j), vload(cpr + j), vload(bqi + j), vload(cqr + j), c, t, ht, SpI, SqI, DpI, DqI);
   emit4(j, SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI);
  }
  for (; j <= jend; ++j) {
   const int i= j;
   double SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
   rot_pair(bpr[i], -cpi[i], bqr[i], -cqi[i], tc[i], tc[i] * tt[i], SpR, SqR, DpR, DqR);
   rot_pair(bpi[i], cpr[i], bqi[i], cqr[i], tc[i], tc[i] * tt[i], SpI, SqI, DpI, DqI);
   const double epr= per[i] + qer[i], epi= pei[i] + qei[i];
   const double emr= per[i] - qer[i], emi= pei[i] - qei[i];
   Br[i]= epr + SpR, Bi[i]= epi + SpI;
   Cr[i]= emr + DpR, Ci[i]= emi + DpI;
   const double er2= per[s - i] + qer[s - i], ei2= -(pei[s - i] + qei[s - i]);
   const double dr2= per[s - i] - qer[s - i], di2= -(pei[s - i] - qei[s - i]);
   Br[i + s]= er2 + SqR, Bi[i + s]= ei2 + SqI;
   Cr[i + s]= dr2 + DqR, Ci[i + s]= di2 + DqI;
   Br[2 * s - i]= epr - SpR, Bi[2 * s - i]= -epi + SpI;
   Cr[2 * s - i]= emr - DpR, Ci[2 * s - i]= -emi + DpI;
   Br[s - i]= per[s - i] + qer[s - i] - SqR, Bi[s - i]= pei[s - i] + qei[s - i] + SqI;
   Cr[s - i]= per[s - i] - qer[s - i] - DqR, Ci[s - i]= pei[s - i] - qei[s - i] + DqI;
  }
  sp= entry;
 }
}

// 実 FFT (半分のスペクトル): 実数列 s[0..2^bits) の DFT (正の指数、ω = e^{+2πi/n}) の k = 0..n/2。
void u_real_seq(const Seq& s, int bits, double* Hr, double* Hi, Ws& ws, const TrigSet& T) {
 const int n= 1 << bits;
 if (n == 1) {
  Hr[0]= s.at(0), Hi[0]= 0.0;
  return;
 }
 if (n == 2) {
  const double x0= s.at(0), x1= s.at(1);
  Hr[0]= x0 + x1, Hi[0]= 0.0;
  Hr[1]= x0 - x1, Hi[1]= 0.0;
  return;
 }
 if (bits <= LEAF_BITS) {
  double* sp= ws.alloc(LEAF_WS);
  switch (bits) {
   case 0: u_leaf<0>(s, Hr, Hi, sp, T); break;
   case 1: u_leaf<1>(s, Hr, Hi, sp, T); break;
   case 2: u_leaf<2>(s, Hr, Hi, sp, T); break;
   case 3: u_leaf<3>(s, Hr, Hi, sp, T); break;
   case 4: u_leaf<4>(s, Hr, Hi, sp, T); break;
   case 5: u_leaf<5>(s, Hr, Hi, sp, T); break;
   case 6: u_leaf<6>(s, Hr, Hi, sp, T); break;
   default: u_leaf<LEAF_BITS>(s, Hr, Hi, sp, T); break;
  }
  ws.pos-= LEAF_WS;
  return;
 }
 const int r= n >> 2;
 const size_t save= ws.pos;
 const int eh= r + 1;
 double* Er= ws.alloc(eh), *Ei= ws.alloc(eh);
 u_real_seq(seq_even(s), bits - 1, Er, Ei, ws, T);
 const int vh= r / 2 + 1;
 double* Br= ws.alloc(vh), *Bi= ws.alloc(vh), *Cr= ws.alloc(vh), *Ci= ws.alloc(vh);
 v_bc_seq(seq_p(s), seq_q(s), bits - 2, Br, Bi, Cr, Ci, ws, T);
 const double* tc= T.c[bits], *tt= T.t[bits];
 Hr[0]= Er[0] + Br[0], Hi[0]= 0.0;
 Hr[2 * r]= Er[0] - Br[0], Hi[2 * r]= 0.0;
 Hr[r]= Er[r], Hi[r]= Cr[0];
 const int jend= r / 2;
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd br= vload(Br + j), bi= vload(Bi + j), cr= vload(Cr + j), ci= vload(Ci + j);
  const vd er= vload(Er + j), ei= vload(Ei + j);
  const vd erj= vrev(vload(Er + r - j - 3)), eij= vrev(vload(Ei + r - j - 3));
  const vd c= vload(tc + j), t= vload(tt + j);
  const vd p1= _mm256_fnmadd_pd(t, ci, br);
  const vd p2= _mm256_fmadd_pd(t, cr, bi);
  const vd q1n= _mm256_fmadd_pd(t, br, ci);
  const vd q2= _mm256_fnmadd_pd(t, bi, cr);
  vstore(Hr + j, _mm256_fmadd_pd(c, p1, er));
  vstore(Hi + j, _mm256_fmadd_pd(c, p2, ei));
  vstore(Hr + j + r, _mm256_fnmadd_pd(c, q1n, erj));
  vstore(Hi + j + r, _mm256_fmsub_pd(c, q2, eij));
  vstore(Hr + 2 * r - j - 3, vrev(_mm256_fnmadd_pd(c, p1, er)));
  vstore(Hi + 2 * r - j - 3, vrev(_mm256_fmsub_pd(c, p2, ei)));
  vstore(Hr + r - j - 3, vrev(_mm256_fmadd_pd(c, q1n, erj)));
  vstore(Hi + r - j - 3, vrev(_mm256_fmadd_pd(c, q2, eij)));
 }
 for (; j <= jend; ++j) {
  const double c= tc[j], t= tt[j];
  const double p1= Br[j] - t * Ci[j], p2= Bi[j] + t * Cr[j];
  const double q1n= Ci[j] + t * Br[j], q2= Cr[j] - t * Bi[j];
  const double er= Er[j], ei= Ei[j], erj= Er[r - j], eij= -Ei[r - j];
  Hr[j]= er + c * p1, Hi[j]= ei + c * p2;
  Hr[j + r]= erj - c * q1n, Hi[j + r]= c * q2 + eij;
  Hr[2 * r - j]= er - c * p1, Hi[2 * r - j]= c * p2 - ei;
  Hr[r - j]= Er[r - j] + c * q1n, Hi[r - j]= Ei[r - j] + c * q2;
 }
 ws.pos= save;
}

// 対の変換 V: 実数列 p, q (長さ 2^bits) の DFT の和と差の半分のスペクトル
//   B = DFT_r(p) + DFT_r(q)、C = DFT_r(p) - DFT_r(q)   (k = 0..r/2)
void v_bc_seq(const Seq& p, const Seq& q, int bits, double* Br, double* Bi, double* Cr, double* Ci, Ws& ws,
              const TrigSet& T) {
 const int r= 1 << bits;
 if (r == 1) {
  const double p0= p.at(0), q0= q.at(0);
  Br[0]= p0 + q0, Bi[0]= 0.0;
  Cr[0]= p0 - q0, Ci[0]= 0.0;
  return;
 }
 if (r == 2) {
  const double p0= p.at(0), p1= p.at(1), q0= q.at(0), q1= q.at(1);
  const double d0= p0 + p1, d1= p0 - p1;
  const double g0= q0 + q1, g1= q0 - q1;
  Br[0]= d0 + g0, Bi[0]= 0.0, Br[1]= d1 + g1, Bi[1]= 0.0;
  Cr[0]= d0 - g0, Ci[0]= 0.0, Cr[1]= d1 - g1, Ci[1]= 0.0;
  return;
 }
 if (bits <= LEAF_BITS) {
  double* sp= ws.alloc(LEAF_WS);
  switch (bits) {
   case 0: v_leaf<0>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 1: v_leaf<1>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 2: v_leaf<2>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 3: v_leaf<3>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 4: v_leaf<4>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 5: v_leaf<5>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   case 6: v_leaf<6>(p, q, Br, Bi, Cr, Ci, sp, T); break;
   default: v_leaf<LEAF_BITS>(p, q, Br, Bi, Cr, Ci, sp, T); break;
  }
  ws.pos-= LEAF_WS;
  return;
 }
 const int s= r >> 2;
 const size_t save= ws.pos;
 const int uh= s + 1, vh= s / 2 + 1;
 double* per= ws.alloc(uh), *pei= ws.alloc(uh);
 double* bpr= ws.alloc(vh), *bpi= ws.alloc(vh), *cpr= ws.alloc(vh), *cpi= ws.alloc(vh);
 u_real_seq(seq_even(p), bits - 1, per, pei, ws, T);
 v_bc_seq(seq_p(p), seq_q(p), bits - 2, bpr, bpi, cpr, cpi, ws, T);
 double* qer= ws.alloc(uh), *qei= ws.alloc(uh);
 double* bqr= ws.alloc(vh), *bqi= ws.alloc(vh), *cqr= ws.alloc(vh), *cqi= ws.alloc(vh);
 u_real_seq(seq_even(q), bits - 1, qer, qei, ws, T);
 v_bc_seq(seq_p(q), seq_q(q), bits - 2, bqr, bqi, cqr, cqi, ws, T);
 Br[0]= (per[0] + qer[0]) + (bpr[0] + bqr[0]), Bi[0]= 0.0;
 Cr[0]= (per[0] - qer[0]) + (bpr[0] - bqr[0]), Ci[0]= 0.0;
 Br[s]= per[s] + qer[s], Bi[s]= cpr[0] + cqr[0];
 Cr[s]= per[s] - qer[s], Ci[s]= cpr[0] - cqr[0];
 Br[2 * s]= (per[0] + qer[0]) - (bpr[0] + bqr[0]), Bi[2 * s]= 0.0;
 Cr[2 * s]= (per[0] - qer[0]) - (bpr[0] - bqr[0]), Ci[2 * s]= 0.0;
 const int jend= s / 2;
 const double* tc= T.c[bits], *tt= T.t[bits], *th= T.ht[bits];
 const vd vzero= _mm256_setzero_pd();
 auto emit4= [&](int j, vd SpR, vd SqR, vd DpR, vd DqR, vd SpI, vd SqI, vd DpI, vd DqI) {
  const vd epr= _mm256_add_pd(vload(per + j), vload(qer + j));
  const vd epi= _mm256_add_pd(vload(pei + j), vload(qei + j));
  const vd emr= _mm256_sub_pd(vload(per + j), vload(qer + j));
  const vd emi= _mm256_sub_pd(vload(pei + j), vload(qei + j));
  vstore(Br + j, _mm256_add_pd(epr, SpR));
  vstore(Bi + j, _mm256_add_pd(epi, SpI));
  vstore(Cr + j, _mm256_add_pd(emr, DpR));
  vstore(Ci + j, _mm256_add_pd(emi, DpI));
  const vd er2= vrev(vload(per + s - j - 3)), eqr2= vrev(vload(qer + s - j - 3));
  const vd ei2= vrev(vload(pei + s - j - 3)), eqi2= vrev(vload(qei + s - j - 3));
  const vd sr= _mm256_add_pd(er2, eqr2), si= _mm256_sub_pd(vzero, _mm256_add_pd(ei2, eqi2));
  const vd dr= _mm256_sub_pd(er2, eqr2), di= _mm256_sub_pd(vzero, _mm256_sub_pd(ei2, eqi2));
  vstore(Br + j + s, _mm256_add_pd(sr, SqR));
  vstore(Bi + j + s, _mm256_add_pd(si, SqI));
  vstore(Cr + j + s, _mm256_add_pd(dr, DqR));
  vstore(Ci + j + s, _mm256_add_pd(di, DqI));
  vstore(Br + 2 * s - j - 3, vrev(_mm256_sub_pd(epr, SpR)));
  vstore(Bi + 2 * s - j - 3, vrev(_mm256_sub_pd(SpI, epi)));
  vstore(Cr + 2 * s - j - 3, vrev(_mm256_sub_pd(emr, DpR)));
  vstore(Ci + 2 * s - j - 3, vrev(_mm256_sub_pd(DpI, emi)));
  vstore(Br + s - j - 3, vrev(_mm256_sub_pd(_mm256_add_pd(er2, eqr2), SqR)));
  vstore(Bi + s - j - 3, vrev(_mm256_add_pd(_mm256_add_pd(ei2, eqi2), SqI)));
  vstore(Cr + s - j - 3, vrev(_mm256_sub_pd(_mm256_sub_pd(er2, eqr2), DqR)));
  vstore(Ci + s - j - 3, vrev(_mm256_add_pd(_mm256_sub_pd(ei2, eqi2), DqI)));
 };
 int j= 1;
 // 小さい角 (|tan| < 0.5) は共有を使わない
 const int jcut= std::min(jend, int(0.4636476090008061 * double(r) / (2.0 * std::numbers::pi)));
 for (; j + 3 <= jcut; j+= 4) {
  const vd c= vload(tc + j), t= vload(tt + j);
  const vd sn= _mm256_mul_pd(t, c);
  vd SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
  rot_direct_v(vload(bpr + j), _mm256_sub_pd(vzero, vload(cpi + j)), vload(bqr + j),
               _mm256_sub_pd(vzero, vload(cqi + j)), c, sn, SpR, SqR, DpR, DqR);
  rot_direct_v(vload(bpi + j), vload(cpr + j), vload(bqi + j), vload(cqr + j), c, sn, SpI, SqI, DpI, DqI);
  emit4(j, SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI);
 }
 for (; j <= jend && j <= jcut; ++j) {
  double SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
  rot_pair(bpr[j], -cpi[j], bqr[j], -cqi[j], tc[j], tc[j] * tt[j], SpR, SqR, DpR, DqR);
  rot_pair(bpi[j], cpr[j], bqi[j], cqr[j], tc[j], tc[j] * tt[j], SpI, SqI, DpI, DqI);
  const double epr= per[j] + qer[j], epi= pei[j] + qei[j];
  const double emr= per[j] - qer[j], emi= pei[j] - qei[j];
  Br[j]= epr + SpR, Bi[j]= epi + SpI;
  Cr[j]= emr + DpR, Ci[j]= emi + DpI;
  const double er2= per[s - j] + qer[s - j], ei2= -(pei[s - j] + qei[s - j]);
  const double dr2= per[s - j] - qer[s - j], di2= -(pei[s - j] - qei[s - j]);
  Br[j + s]= er2 + SqR, Bi[j + s]= ei2 + SqI;
  Cr[j + s]= dr2 + DqR, Ci[j + s]= di2 + DqI;
  Br[2 * s - j]= epr - SpR, Bi[2 * s - j]= -epi + SpI;
  Cr[2 * s - j]= emr - DpR, Ci[2 * s - j]= -emi + DpI;
  Br[s - j]= per[s - j] + qer[s - j] - SqR, Bi[s - j]= pei[s - j] + qei[s - j] + SqI;
  Cr[s - j]= per[s - j] - qer[s - j] - DqR, Ci[s - j]= pei[s - j] - qei[s - j] + DqI;
 }
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vload(tc + j), t= vload(tt + j), ht= vload(th + j);
  vd SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
  rot_pair_v(vload(bpr + j), _mm256_sub_pd(vzero, vload(cpi + j)), vload(bqr + j),
             _mm256_sub_pd(vzero, vload(cqi + j)), c, t, ht, SpR, SqR, DpR, DqR);
  rot_pair_v(vload(bpi + j), vload(cpr + j), vload(bqi + j), vload(cqr + j), c, t, ht, SpI, SqI, DpI, DqI);
  emit4(j, SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI);
 }
 for (; j <= jend; ++j) {
  double SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
  rot_pair(bpr[j], -cpi[j], bqr[j], -cqi[j], tc[j], tc[j] * tt[j], SpR, SqR, DpR, DqR);
  rot_pair(bpi[j], cpr[j], bqi[j], cqr[j], tc[j], tc[j] * tt[j], SpI, SqI, DpI, DqI);
  const double epr= per[j] + qer[j], epi= pei[j] + qei[j];
  const double emr= per[j] - qer[j], emi= pei[j] - qei[j];
  Br[j]= epr + SpR, Bi[j]= epi + SpI;
  Cr[j]= emr + DpR, Ci[j]= emi + DpI;
  const double er2= per[s - j] + qer[s - j], ei2= -(pei[s - j] + qei[s - j]);
  const double dr2= per[s - j] - qer[s - j], di2= -(pei[s - j] - qei[s - j]);
  Br[j + s]= er2 + SqR, Bi[j + s]= ei2 + SqI;
  Cr[j + s]= dr2 + DqR, Ci[j + s]= di2 + DqI;
  Br[2 * s - j]= epr - SpR, Bi[2 * s - j]= -epi + SpI;
  Cr[2 * s - j]= emr - DpR, Ci[2 * s - j]= -emi + DpI;
  Br[s - j]= per[s - j] + qer[s - j] - SqR, Bi[s - j]= pei[s - j] + qei[s - j] + SqI;
  Cr[s - j]= per[s - j] - qer[s - j] - DqR, Ci[s - j]= pei[s - j] - qei[s - j] + DqI;
 }
 ws.pos= save;
}

// 複素 FFT: x = ar + i ai (長さ 2^bits) の DFT (全長) を返す。
// 実部と虚部を別々の実 FFT にして、式 (12) で戻す。merge の回転は式 (13) で 2 つずつまとめる。
void r_cplx(const double* ar, const double* ai, int bits, double* Xr, double* Xi, Ws& ws, const TrigSet& T) {
 const int n= 1 << bits;
 if (n == 1) {
  Xr[0]= ar[0], Xi[0]= ai[0];
  return;
 }
 if (n == 2) {
  Xr[0]= ar[0] + ar[1], Xi[0]= ai[0] + ai[1];
  Xr[1]= ar[0] - ar[1], Xi[1]= ai[0] - ai[1];
  return;
 }
 const int r= n >> 2;
 const size_t save= ws.pos;
 const int eh= r + 1, vh= r / 2 + 1;
 double* Ear= ws.alloc(eh), *Eai= ws.alloc(eh);
 double* Bar= ws.alloc(vh), *Bai= ws.alloc(vh), *Car= ws.alloc(vh), *Cai= ws.alloc(vh);
 double* Ebr= ws.alloc(eh), *Ebi= ws.alloc(eh);
 double* Bbr= ws.alloc(vh), *Bbi= ws.alloc(vh), *Cbr= ws.alloc(vh), *Cbi= ws.alloc(vh);
 {
  const u32 mask= u32(n - 1);
  const Seq ars{ar, 0, 1, mask}, ais{ai, 0, 1, mask};
  u_real_seq(seq_even(ars), bits - 1, Ear, Eai, ws, T);
  v_bc_seq(seq_p(ars), seq_q(ars), bits - 2, Bar, Bai, Car, Cai, ws, T);
  u_real_seq(seq_even(ais), bits - 1, Ebr, Ebi, ws, T);
  v_bc_seq(seq_p(ais), seq_q(ais), bits - 2, Bbr, Bbi, Cbr, Cbi, ws, T);
 }
 Xr[0]= Ear[0] + Bar[0], Xi[0]= Ebr[0] + Bbr[0];
 Xr[2 * r]= Ear[0] - Bar[0], Xi[2 * r]= Ebr[0] - Bbr[0];
 Xr[r]= Ear[r] - Cbr[0], Xi[r]= Car[0] + Ebr[r];
 Xr[3 * r]= Ear[r] + Cbr[0], Xi[3 * r]= Ebr[r] - Car[0];
 const int jend= r / 2;
 const double* tc= T.c[bits], *tt= T.t[bits], *th= T.ht[bits];
 const vd vzero= _mm256_setzero_pd();
 auto emit4= [&](int j, vd Sx1, vd Sy1, vd Dx1, vd Dy1, vd Sx2, vd Sy2, vd Dx2, vd Dy2) {
  const vd ear= vload(Ear + j), eai= vload(Eai + j), ebr= vload(Ebr + j), ebi= vload(Ebi + j);
  const vd ear2= vrev(vload(Ear + r - j - 3)), eai2= _mm256_sub_pd(vzero, vrev(vload(Eai + r - j - 3)));
  const vd ebr2= vrev(vload(Ebr + r - j - 3)), ebi2= _mm256_sub_pd(vzero, vrev(vload(Ebi + r - j - 3)));
  const vd d1= _mm256_sub_pd(ear, ebi), s1= _mm256_add_pd(eai, ebr);
  const vd d2= _mm256_add_pd(ear, ebi), s2= _mm256_sub_pd(ebr, eai);
  const vd d3= _mm256_sub_pd(ear2, ebi2), s3= _mm256_add_pd(eai2, ebr2);
  const vd d4= _mm256_add_pd(ear2, ebi2), s4= _mm256_sub_pd(ebr2, eai2);
  vstore(Xr + j, _mm256_add_pd(d1, Dx1));
  vstore(Xi + j, _mm256_add_pd(s1, Sx2));
  vstore(Xr + n - j - 3, vrev(_mm256_add_pd(d2, Sx1)));
  vstore(Xi + n - j - 3, vrev(_mm256_sub_pd(s2, Dx2)));
  vstore(Xr + j + r, _mm256_add_pd(d3, Dy1));
  vstore(Xi + j + r, _mm256_add_pd(s3, Sy2));
  vstore(Xr + n - j - r - 3, vrev(_mm256_add_pd(d4, Sy1)));
  vstore(Xi + n - j - r - 3, vrev(_mm256_sub_pd(s4, Dy2)));
  vstore(Xr + j + 2 * r, _mm256_sub_pd(d1, Dx1));
  vstore(Xi + j + 2 * r, _mm256_sub_pd(s1, Sx2));
  vstore(Xr + n - j - 2 * r - 3, vrev(_mm256_sub_pd(d2, Sx1)));
  vstore(Xi + n - j - 2 * r - 3, vrev(_mm256_add_pd(s2, Dx2)));
  vstore(Xr + j + 3 * r, _mm256_sub_pd(d3, Dy1));
  vstore(Xi + j + 3 * r, _mm256_sub_pd(s3, Sy2));
  vstore(Xr + n - j - 3 * r - 3, vrev(_mm256_sub_pd(d4, Sy1)));
  vstore(Xi + n - j - 3 * r - 3, vrev(_mm256_add_pd(s4, Dy2)));
 };
 auto emit1= [&](int j) {
  double Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2;
  rot_pair(Bar[j], -Cai[j], Bbi[j], Cbr[j], tc[j], tc[j] * tt[j], Sx1, Sy1, Dx1, Dy1);
  rot_pair(Bai[j], Car[j], Bbr[j], -Cbi[j], tc[j], tc[j] * tt[j], Sx2, Sy2, Dx2, Dy2);
  const double ear= Ear[j], eai= Eai[j], ebr= Ebr[j], ebi= Ebi[j];
  Xr[j]= ear - ebi + Dx1, Xi[j]= eai + ebr + Sx2;
  Xr[n - j]= ear + ebi + Sx1, Xi[n - j]= ebr - eai - Dx2;
  const double ear2= Ear[r - j], eai2= -Eai[r - j], ebr2= Ebr[r - j], ebi2= -Ebi[r - j];
  Xr[j + r]= ear2 - ebi2 + Dy1, Xi[j + r]= eai2 + ebr2 + Sy2;
  Xr[n - j - r]= ear2 + ebi2 + Sy1, Xi[n - j - r]= ebr2 - eai2 - Dy2;
  Xr[j + 2 * r]= ear - ebi - Dx1, Xi[j + 2 * r]= eai + ebr - Sx2;
  Xr[n - j - 2 * r]= ear + ebi - Sx1, Xi[n - j - 2 * r]= ebr - eai + Dx2;
  Xr[j + 3 * r]= ear2 - ebi2 - Dy1, Xi[j + 3 * r]= eai2 + ebr2 - Sy2;
  Xr[n - j - 3 * r]= ear2 + ebi2 - Sy1, Xi[n - j - 3 * r]= ebr2 - eai2 + Dy2;
 };
 int j= 1;
 const int jcut= std::min(jend, int(0.4636476090008061 * double(n) / (2.0 * std::numbers::pi) * 0.5));
 for (; j + 3 <= jcut; j+= 4) {
  const vd c= vload(tc + j), t= vload(tt + j);
  const vd sn= _mm256_mul_pd(t, c);
  vd Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2;
  rot_direct_v(vload(Bar + j), _mm256_sub_pd(vzero, vload(Cai + j)), vload(Bbi + j), vload(Cbr + j), c, sn,
               Sx1, Sy1, Dx1, Dy1);
  rot_direct_v(vload(Bai + j), vload(Car + j), vload(Bbr + j), _mm256_sub_pd(vzero, vload(Cbi + j)), c, sn,
               Sx2, Sy2, Dx2, Dy2);
  emit4(j, Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2);
 }
 for (; j <= jend && j <= jcut; ++j) emit1(j);
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vload(tc + j), t= vload(tt + j), ht= vload(th + j);
  vd Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2;
  rot_pair_v(vload(Bar + j), _mm256_sub_pd(vzero, vload(Cai + j)), vload(Bbi + j), vload(Cbr + j), c, t, ht,
             Sx1, Sy1, Dx1, Dy1);
  rot_pair_v(vload(Bai + j), vload(Car + j), vload(Bbr + j), _mm256_sub_pd(vzero, vload(Cbi + j)), c, t, ht,
             Sx2, Sy2, Dx2, Dy2);
  emit4(j, Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2);
 }
 for (; j <= jend; ++j) emit1(j);
 ws.pos= save;
}

void u_real(const double* x, int bits, double* Hr, double* Hi, Ws& ws, const TrigSet& T) {
 u_real_seq(Seq{x, 0, 1, u32((1u << bits) - 1)}, bits, Hr, Hi, ws, T);
}
void v_bc(const double* p, const double* q, int bits, double* Br, double* Bi, double* Cr, double* Ci, Ws& ws,
          const TrigSet& T) {
 const u32 mask= u32((1u << bits) - 1);
 v_bc_seq(Seq{p, 0, 1, mask}, Seq{q, 0, 1, mask}, bits, Br, Bi, Cr, Ci, ws, T);
}

// 実数列の逆変換: 半分のスペクトル H[0..R/2] (H = DFT_R(x)) から x[0..R) を求める (正規化済み)。
// 偶奇に分けると R/2 点の複素逆変換 1 本になる。角度 2πk/R (k = 0..R/2) はレベル bits の表から
// 作る (k > R/8 は cos(π/2-x), cos(π-x) の関係で読み替える)。
void inv_real_half(const double* Hr, const double* Hi, int bits, double* x, Ws& ws, const TrigSet& T) {
 const int R= 1 << bits, m= R >> 1;
 const double invm= 1.0 / double(m);
 const size_t save= ws.pos;
 double* Cr= ws.alloc(m), *Ci= ws.alloc(m);
 const double* tc= T.c[bits], *tt= T.t[bits], *th= T.ht[bits];
 // k = 0
 {
  const double er= 0.5 * (Hr[0] + Hr[m]);
  Cr[0]= er;
  Ci[0]= 0.5 * (Hr[0] - Hr[m]);
 }
 // 4 レーンで k = k0..k0+3 の C を作る。tw は (wc, ws) = (cos 2πk/R, sin 2πk/R)。
 auto c_chunk= [&](int k0, vd hr, vd hi, vd gr, vd gi, vd wc, vd ws_, bool rev_store) {
  const vd half= _mm256_set1_pd(0.5);
  const vd er= _mm256_mul_pd(_mm256_add_pd(hr, gr), half);
  const vd ei= _mm256_mul_pd(_mm256_add_pd(hi, gi), half);
  const vd ur= _mm256_mul_pd(_mm256_sub_pd(hr, gr), half);
  const vd ui= _mm256_mul_pd(_mm256_sub_pd(hi, gi), half);
  // O = U * conj(ω^k) = (ur + i ui)(wc - i ws)
  const vd orr= _mm256_add_pd(_mm256_mul_pd(ur, wc), _mm256_mul_pd(ui, ws_));
  const vd oi= _mm256_sub_pd(_mm256_mul_pd(ui, wc), _mm256_mul_pd(ur, ws_));
  const vd cr= _mm256_sub_pd(er, oi), ci= _mm256_add_pd(ei, orr);
  if (rev_store) vstore(Cr + m - k0 - 3, vrev(cr)), vstore(Ci + m - k0 - 3, vrev(ci));
  else vstore(Cr + k0, cr), vstore(Ci + k0, ci);
 };
 const int q= R / 8;  // 表は j <= R/8+3
 const int h1= R / 4;  // R/8 < k <= R/4: k' = R/4 - k, (cos,sin) = (sin', cos')
 const int h3= 3 * R / 8;  // R/4 < k < R/2: k'' = R/2 - k, (cos,sin) = (-cos'', sin'')
 // [1, q]: 表のまま (k は逆順で使う? 順方向)
 int k= 1;
 for (; k + 3 <= q; k+= 4) {
  const vd gr= vrev(vload(Hr + m - k - 3)), gi= _mm256_sub_pd(_mm256_setzero_pd(), vrev(vload(Hi + m - k - 3)));
  const vd c= vload(tc + k), t= vload(tt + k);
  c_chunk(k, vload(Hr + k), vload(Hi + k), gr, gi, c, _mm256_mul_pd(t, c), false);
 }
 // 端 (k <= q) は標量
 for (; k <= q && k < m; ++k) {
  const int km= m - k;
  const double hr= Hr[k], hi= Hi[k], gr= Hr[km], gi= -Hi[km];
  const double er= 0.5 * (hr + gr), ei= 0.5 * (hi + gi);
  const double ur= 0.5 * (hr - gr), ui= 0.5 * (hi - gi);
  const double c= tc[k], s= c * tt[k];
  Cr[k]= er - (ui * c - ur * s), Ci[k]= ei + (ur * c + ui * s);
 }
 // (q, h1]: k' = h1 - k: 逆順の読み込み。c = s_{k'}, s = c_{k'}。
 for (; k + 3 <= h1; k+= 4) {
  const vd kp= vrev(vload(tc + h1 - k - 3)), ktp= vrev(vload(tt + h1 - k - 3));
  const vd wc= _mm256_mul_pd(ktp, kp), ws_= kp;  // (sin', cos')
  const vd gr= vrev(vload(Hr + m - k - 3)), gi= _mm256_sub_pd(_mm256_setzero_pd(), vrev(vload(Hi + m - k - 3)));
  c_chunk(k, vload(Hr + k), vload(Hi + k), gr, gi, wc, ws_, false);
 }
 for (; k <= h1; ++k) {
  const int km= m - k;
  const double hr= Hr[k], hi= Hi[k], gr= Hr[km], gi= -Hi[km];
  const double er= 0.5 * (hr + gr), ei= 0.5 * (hi + gi);
  const double ur= 0.5 * (hr - gr), ui= 0.5 * (hi - gi);
  const int kp= h1 - k;
  const double c= tc[kp] * tt[kp], s= tc[kp];
  Cr[k]= er - (ui * c - ur * s), Ci[k]= ei + (ur * c + ui * s);
 }
 // (h1, h3]: j = k - h1, (cos,sin) = (-s_j, c_j)
 for (; k + 3 <= h3; k+= 4) {
  const vd cj= vload(tc + k - h1), tj= vload(tt + k - h1);
  const vd wc= _mm256_sub_pd(_mm256_setzero_pd(), _mm256_mul_pd(tj, cj)), ws_= cj;
  const vd gr= vrev(vload(Hr + m - k - 3)), gi= _mm256_sub_pd(_mm256_setzero_pd(), vrev(vload(Hi + m - k - 3)));
  c_chunk(k, vload(Hr + k), vload(Hi + k), gr, gi, wc, ws_, false);
 }
 for (; k <= h3; ++k) {
  const int km= m - k;
  const double hr= Hr[k], hi= Hi[k], gr= Hr[km], gi= -Hi[km];
  const double er= 0.5 * (hr + gr), ei= 0.5 * (hi + gi);
  const double ur= 0.5 * (hr - gr), ui= 0.5 * (hi - gi);
  const int j2= k - h1;
  const double c= -(tc[j2] * tt[j2]), s= tc[j2];
  Cr[k]= er - (ui * c - ur * s), Ci[k]= ei + (ur * c + ui * s);
 }
 // (h3, m): k'' = R/2 - k: 逆順の読み込み、(-c'', s'')
 for (; k + 3 < m; k+= 4) {
  const int kk= R / 2 - k;
  const vd kp= vrev(vload(tc + kk - 3)), ktp= vrev(vload(tt + kk - 3));
  const vd wc= _mm256_sub_pd(_mm256_setzero_pd(), kp), ws_= _mm256_mul_pd(ktp, kp);
  const vd gr= vrev(vload(Hr + m - k - 3)), gi= _mm256_sub_pd(_mm256_setzero_pd(), vrev(vload(Hi + m - k - 3)));
  c_chunk(k, vload(Hr + k), vload(Hi + k), gr, gi, wc, ws_, false);
 }
 for (; k < m; ++k) {
  const int km= m - k;
  const double hr= Hr[k], hi= Hi[k], gr= Hr[km], gi= -Hi[km];
  const double er= 0.5 * (hr + gr), ei= 0.5 * (hi + gi);
  const double ur= 0.5 * (hr - gr), ui= 0.5 * (hi - gi);
  const int kk= R / 2 - k;
  const double c= -tc[kk], s= tc[kk] * tt[kk];
  Cr[k]= er - (ui * c - ur * s), Ci[k]= ei + (ur * c + ui * s);
 }
 (void)th;
 // conj(C) を前方変換し、共役して 1/m 倍 = IDFT_m(C) = x_even + i x_odd
 for (int l= 0; l < m; ++l) Ci[l]= -Ci[l];
 double* Tr= ws.alloc(m), *Ti= ws.alloc(m);
 r_cplx(Cr, Ci, bits - 1, Tr, Ti, ws, T);
 int l= 0;
 const vd vinvm= _mm256_set1_pd(invm);
 for (; l + 3 < m; l+= 4) {
  const vd a= _mm256_mul_pd(vload(Tr + l), vinvm);
  const vd b= _mm256_mul_pd(_mm256_sub_pd(_mm256_setzero_pd(), vload(Ti + l)), vinvm);
  const vd lo= _mm256_unpacklo_pd(a, b), hi= _mm256_unpackhi_pd(a, b);
  vstore(x + 2 * l, _mm256_permute2f128_pd(lo, hi, 0x20));
  vstore(x + 2 * l + 4, _mm256_permute2f128_pd(lo, hi, 0x31));
 }
 for (; l < m; ++l) x[2 * l]= Tr[l] * invm, x[2 * l + 1]= -Ti[l] * invm;
 ws.pos= save;
}

[[gnu::always_inline]] inline void measure_digit(double v) {
#ifdef NEO_FFT_MEASURE
 const double d= std::fabs(v - std::nearbyint(v));
 if (d > measure_max_err) measure_max_err= d;
#else
 (void)v;
#endif
}

// 法 M の畳み込み 1 本 (巡回 x^R - 1、R <= 2^21)。R は 2 の冪。
template <class K> void single_mod(const K* a, int n, const K* b, int m, int lo, int hi, K* out, int R, bool same) {
 using Z= K;
 const u32 M= Z::mod();
 if (M == 1) {
  for (int k= lo; k < hi; ++k) out[k - lo]= K();
  return;
 }
 static_assert(std::is_standard_layout_v<K> && sizeof(K) == 4);
 const int bits= __builtin_ctz(unsigned(R));
 TrigSet ts;
 ts.build(bits);
 splitmix64_internal::SplitMix64 rng(0x243f6a8885a308d3ull ^ (u64(M) * 0x9e3779b97f4a7c15ull));
 u32 r= 1;
 for (;;) {
  r= u32(rng.next() % M);
  if (r != 0 && inv_gcd(r, M).first == 1) break;
 }
 const u32 ir= inv_mod(r, M);
 const u32 split= u32(std::sqrt(double(M))) + 1;
 const u32 splitspl= u32(u64(split) * split % M);
 const u32 half= M >> 1;
 const int hs= R / 2 + 1;
 const int nseq= same ? 2 : 4;  // 桁の列 (lo, hi) × (a, b)
 const size_t save= 0;
 const size_t pool_size= (size_t)R * 5 + 4096;
 Vec pool(pool_size);
 Ws ws{pool.data(), 0, pool_size};
 // 入力を r^{i+1} でひねり、符号つきの桁 (lo, hi) に分ける。
 Vec digs((size_t)nseq * R);
 auto pack= [&](const K* src, int len, double* dlo, double* dhi) {
  u32 cur= r;
  for (int i= 0; i < R; ++i) {
   if (i < len) {
    const u32 v= u32(u64(src[i].val()) * cur % M);
    const i64 sv= v >= half ? i64(v) - i64(M) : i64(v);
    const double q= std::nearbyint(double(sv) / double(split));
    dlo[i]= double(sv) - q * double(split);
    dhi[i]= q;
   } else {
    dlo[i]= 0.0, dhi[i]= 0.0;
   }
   cur= u32(u64(cur) * r % M);
  }
 };
 pack(a, n, digs.data(), digs.data() + R);
 if (!same) pack(b, m, digs.data() + 2 * (size_t)R, digs.data() + 3 * (size_t)R);
 // 半分のスペクトル (各 hs 複素)。seq ごとに 2 本ずつ。
 Vec spec((size_t)nseq * 2 * hs);
 auto untangle= [&](const double* Xr, const double* Xi, double* Sr, double* Si, double* Tr, double* Ti) {
  for (int k= 0; k < hs; ++k) {
   const int rk= (k == 0) ? 0 : R - k;
   const double xr= Xr[k], xi= Xi[k], gr= Xr[rk], gi= -Xi[rk];
   Sr[k]= 0.5 * (xr + gr), Si[k]= 0.5 * (xi + gi);
   Tr[k]= 0.5 * (xi - gi), Ti[k]= -0.5 * (xr - gr);
  }
 };
 {
  Vec Xr(R), Xi(R);
  for (int p= 0; p < nseq; p+= 2) {
   r_cplx(digs.data() + (size_t)p * R, digs.data() + (size_t)(p + 1) * R, bits, Xr.data(), Xi.data(), ws, ts);
   double* S0r= spec.data() + (size_t)p * 2 * hs, *S0i= S0r + hs;
   double* S1r= spec.data() + (size_t)(p + 1) * 2 * hs, *S1i= S1r + hs;
   untangle(Xr.data(), Xi.data(), S0r, S0i, S1r, S1i);
  }
 }
 // 点ごとの積: 3 本の半分のスペクトル (ll, cross, hh)。
 Vec Pll(2 * hs), Pcr(2 * hs), Phh(2 * hs);
 for (int k= 0; k < hs; ++k) {
  const int o0= 0, o1= 2 * hs, o2= (same ? 0 : 4 * hs), o3= (same ? 2 * hs : 6 * hs);
  // seq 0,1 = a の lo, hi; seq 2,3 = b の lo, hi (same のとき seq 0,1 は同じ入力)
  const double a_r= spec[o0 + k], a_i= spec[o0 + hs + k];
  const double h_r= spec[o1 + k], h_i= spec[o1 + hs + k];
  double c_r, c_i, hh_r, hh_i, cr_r, cr_i;
  if (same) {
   cr_r= 2.0 * (a_r * h_r - a_i * h_i);
   cr_i= 2.0 * (a_r * h_i + a_i * h_r);
   hh_r= h_r * h_r - h_i * h_i;
   hh_i= 2.0 * h_r * h_i;
   c_r= a_r * a_r - a_i * a_i;
   c_i= 2.0 * a_r * a_i;
  } else {
   const double b_r= spec[o2 + k], b_i= spec[o2 + hs + k];
   const double d_r= spec[o3 + k], d_i= spec[o3 + hs + k];
   c_r= a_r * b_r - a_i * b_i;
   c_i= a_r * b_i + a_i * b_r;
   hh_r= h_r * d_r - h_i * d_i;
   hh_i= h_r * d_i + h_i * d_r;
   // cross = lo_a*hi_b + hi_a*lo_b
   cr_r= (a_r * d_r - a_i * d_i) + (h_r * b_r - h_i * b_i);
   cr_i= (a_r * d_i + a_i * d_r) + (h_r * b_i + h_i * b_r);
  }
  Pll[k]= c_r, Pll[hs + k]= c_i;
  Phh[k]= hh_r, Phh[hs + k]= hh_i;
  Pcr[k]= cr_r, Pcr[hs + k]= cr_i;
 }
 // 逆変換 (3 本) → 実数列 xlo, xcross, xhi
 Vec xlo(R), xcross(R), xhi(R);
 inv_real_half(Pll.data(), Pll.data() + hs, bits, xlo.data(), ws, ts);
 inv_real_half(Pcr.data(), Pcr.data() + hs, bits, xcross.data(), ws, ts);
 inv_real_half(Phh.data(), Phh.data() + hs, bits, xhi.data(), ws, ts);
 // 戻す: A = lo*lo + cross*split + hi*hi*split^2 を丸めて、ir^{k+2} を掛けて法 M に戻す。
 u32 cur= u32(u64(ir) * ir % M);
 for (int k= 0; k < hi; ++k) {
  if (k >= lo) {
   measure_digit(xlo[k]), measure_digit(xcross[k]), measure_digit(xhi[k]);
   const i64 A0= std::llround(xlo[k]), A1= std::llround(xcross[k]), A2= std::llround(xhi[k]);
   const i64 Ai= i64(u64(A0) + u64(A1) * u64(split) + u64(A2) * u64(splitspl));
   out[k - lo]= Z::raw((Z(i64(Ai)) * Z::raw(cur)).val());
  }
  cur= u32(u64(cur) * ir % M);
 }
 (void)save;
}

template <class K> void convolve_dispatch(const K* a, int n, const K* b, int m, int lo, int hi, K* out);

// 入力を半分に割る Karatsuba。R > 2^20 (2^21) のとき使う (complex_fft.hpp と同じ)。
template <class K> void split_mod(const K* a, int n, const K* b, int m, int lo, int hi, K* out, int R) {
 const int h= std::max(1, R >> 2);
 const int n0= std::min(n, h), n1= std::max(0, n - h);
 const int m0= std::min(m, h), m1= std::max(0, m - h);
 auto run= [&](const K* x, int nx, const K* y, int ny) {
  std::vector<K> res(std::size_t(nx + ny - 1));
  convolve_dispatch<K>(x, nx, y, ny, 0, nx + ny - 1, res.data());
  return res;
 };
 std::vector<K> p0= run(a, n0, b, m0);
 std::vector<K> p2;
 if (n1 > 0 && m1 > 0) p2= run(a + h, n1, b + h, m1);
 const int ns= std::max(n0, n1), ms= std::max(m0, m1);
 std::vector<K> sa= std::vector<K>(std::size_t(ns)), sb= std::vector<K>(std::size_t(ms));
 std::copy(a, a + n0, sa.begin());
 for (int i= 0; i < n1; ++i) sa[i]+= a[h + i];
 std::copy(b, b + m0, sb.begin());
 for (int i= 0; i < m1; ++i) sb[i]+= b[h + i];
 std::vector<K> ps= run(sa.data(), ns, sb.data(), ms);
 for (int k= lo; k < hi; ++k) {
  K v= K();
  if (k < int(p0.size())) v+= p0[k];
  if (k >= 2 * h && k - 2 * h < int(p2.size())) v+= p2[k - 2 * h];
  if (k >= h) {
   const int j= k - h;
   if (j < int(ps.size())) v+= ps[j];
   if (j < int(p0.size())) v-= p0[j];
   if (j < int(p2.size())) v-= p2[j];
  }
  out[k - lo]= v;
 }
}

// 2^64 の畳み込み 1 本。ND 桁 (WB bit ずつ、符号つき) に分ける。
template <int ND, int WB>
void single_u64(const u64* a, int n, const u64* b, int m, int lo, int hi, u64* out, int R, bool same) {
 static_assert(ND * WB >= 64);
 const int bits= __builtin_ctz(unsigned(R));
 constexpr u64 LOWMASK= (u64(1) << WB) - 1;
 constexpr u64 NEGB= u64(1) << WB;
 constexpr u64 SIGNB= u64(1) << (WB - 1);
 splitmix64_internal::SplitMix64 rng(0x13198a2e03707344ull);
 const u64 r= rng.next() | 1ull;
 const u64 ir= inv64_internal::inv64(r);
 const int hs= R / 2 + 1;
 TrigSet ts;
 ts.build(bits);
 const size_t pool_size= (size_t)R * 5 + 4096;
 Vec pool(pool_size);
 Ws ws{pool.data(), 0, pool_size};
 Vec digs((size_t)(same ? ND : 2 * ND) * R);
 auto pack= [&](const u64* src, int len, double* dst) {
  u64 cur= r;
  for (int i= 0; i < R; ++i) {
   u64 v= i < len ? src[i] * cur : 0;
   for (int z= 0; z < ND; ++z) {
    const u64 low= v & LOWMASK;
    const i64 dz= low >= SIGNB ? i64(low) - i64(NEGB) : i64(low);
    v= (v >> WB) + u64(dz < 0);
    dst[(size_t)z * R + i]= double(dz);
   }
   cur*= r;
  }
 };
 pack(a, n, digs.data());
 if (!same) pack(b, m, digs.data() + (size_t)ND * R);
 // 前方: 2 本ずつ r_cplx、余りは u_real
 const int nseq= same ? ND : 2 * ND;
 Vec spec((size_t)nseq * 2 * hs);
 for (int p= 0; p < nseq; p+= 2) {
  const double* x0= digs.data() + (size_t)p * R;
  double* S0r= spec.data() + (size_t)p * 2 * hs, *S0i= S0r + hs;
  if (p + 1 < nseq) {
   const double* x1= digs.data() + (size_t)(p + 1) * R;
   Vec Xr(R), Xi(R);
   r_cplx(x0, x1, bits, Xr.data(), Xi.data(), ws, ts);
   double* S1r= spec.data() + (size_t)(p + 1) * 2 * hs, *S1i= S1r + hs;
   for (int k= 0; k < hs; ++k) {
    const int rk= (k == 0) ? 0 : R - k;
    const double xr= Xr[k], xi= Xi[k], gr= Xr[rk], gi= -Xi[rk];
    S0r[k]= 0.5 * (xr + gr), S0i[k]= 0.5 * (xi + gi);
    S1r[k]= 0.5 * (xi - gi), S1i[k]= -0.5 * (xr - gr);
   }
  } else {
   u_real(x0, bits, S0r, S0i, ws, ts);
  }
 }
 // 積: C_z = Σ_{i+j=z} S_i S_j (same は順序つき)、一般は A と B の積。
 Vec prod((size_t)ND * 2 * hs);
 for (int k = 0; k < hs; ++k) {
  for (int z = 0; z < ND; ++z) {
   double sr = 0, si = 0;
   if (same) {
    for (int i = 0; i <= z; ++i) {
     const int j = z - i;
     const double ar = spec[(size_t)i * 2 * hs + k], ai = spec[(size_t)i * 2 * hs + hs + k];
     const double br = spec[(size_t)j * 2 * hs + k], bi = spec[(size_t)j * 2 * hs + hs + k];
     sr += ar * br - ai * bi;
     si += ar * bi + ai * br;
    }
   } else {
    for (int i = 0; i <= z; ++i) {
     const int j = z - i;
     const double ar = spec[(size_t)i * 2 * hs + k], ai = spec[(size_t)i * 2 * hs + hs + k];
     const double br = spec[(size_t)(ND + j) * 2 * hs + k], bi = spec[(size_t)(ND + j) * 2 * hs + hs + k];
     sr += ar * br - ai * bi;
     si += ar * bi + ai * br;
    }
   }
   prod[(size_t)z * 2 * hs + k]= sr;
   prod[(size_t)z * 2 * hs + hs + k]= si;
  }
 }
 // 逆変換 (ND 本) → digs の先頭 ND 行を実数列として使い回す
 for (int z = 0; z < ND; ++z) {
  inv_real_half(prod.data() + (size_t)z * 2 * hs, prod.data() + (size_t)z * 2 * hs + hs, bits,
                digs.data() + (size_t)z * R, ws, ts);
 }
 u64 cur= ir * ir;
 for (int k = 0; k < hi; ++k) {
  if (k >= lo) {
   u64 v= 0;
   for (int z = 0; z < ND; ++z) {
    const double d= digs[(size_t)z * R + k];
    measure_digit(d);
    v+= u64(i64(std::llround(d))) << (WB * z);
   }
   out[k - lo]= v * cur;
  }
  cur*= ir;
 }
}

template <class K> void convolve_dispatch(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
 if (lo >= hi) return;
 if (std::min(n, m) < NAIVE_MIN && (long long)n * m <= NAIVE_TERMS) {
  Naive::convolve_range(a, n, b, m, lo, hi, out);
  return;
 }
 assert(n + m - 1 <= MAX_LEN);
 const int need= std::max(hi, n + m - 1 - lo);
 const int R= ceil_pow2(need);
 const bool same= a == b && n == m;
 if constexpr (is_zmod_v<K>) {
  if (R <= MOD_SINGLE) single_mod<K>(a, n, b, m, lo, hi, out, R, same);
  else split_mod<K>(a, n, b, m, lo, hi, out, R);
 } else {
  static_assert(std::is_same_v<K, unsigned long long>, "Reflect の係数は ZMod か unsigned long long");
  if (R <= U64_SINGLE) single_u64<4, 16>(a, n, b, m, lo, hi, out, R, same);
  else single_u64<5, 13>(a, n, b, m, lo, hi, out, R, same);
 }
}
}  // namespace reflect_internal

struct Fft {
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  reflect_internal::convolve_dispatch<K>(a, n, b, m, lo, hi, out);
 }
};
