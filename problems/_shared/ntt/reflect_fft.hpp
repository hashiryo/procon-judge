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
struct Trig {
 const double* c;
 const double* s;
 int stride;
};

// 作業領域。配列からポインタを積み上げるだけ。深さ優先で pos を戻して使い回す。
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

// 式 (13): 同じ角度 θ (cos 側、|tan θ| <= 1) の 2 つの回転
//   R(x, y) = h (x + t y, y - t x)  (h = cos θ, t = tan θ)
// の和と差を、中間の値 d を共有して作る。
//   S = R(x1,y1) + R(x2,y2) = (Sx, Sy)、D = R(x1,y1) - R(x2,y2) = (Dx, Dy)。
[[gnu::always_inline]] inline void rot_pair(double x1, double y1, double x2, double y2, double h, double sn,
                                            double& Sx, double& Sy, double& Dx, double& Dy) {
 const double t= sn / h;
 if (!(std::fabs(t) >= 0.5)) {
  // |t| が小さい角では d - c x1 の桁落ちが 1/t 倍に増えるので、共有を使わず 2 つの回転を直接作る。
  const double p1= h * (x1 + t * y1), q1= h * (y1 - t * x1);
  const double p2= h * (x2 + t * y2), q2= h * (y2 - t * x2);
  Sx= p1 + p2, Dx= p1 - p2;
  Sy= q1 + q2, Dy= q1 - q2;
  return;
 }
 const double ht= h / t;  // cos / tan = cos^2 / sin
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

void u_real(const double* x, int n, double* Hr, double* Hi, Ws& ws, Trig tg);
void v_bc(const double* p, const double* q, int r, double* Br, double* Bi, double* Cr, double* Ci, Ws& ws, Trig tg);
void r_cplx(const double* ar, const double* ai, int n, double* Xr, double* Xi, Ws& ws, Trig tg);

// 実 FFT (半分のスペクトル): 実数列 x[0..n) の DFT (正の指数、ω = e^{+2πi/n}) の k = 0..n/2 を返す。
// H[0], H[n/2] は実数。tg は長さ n の角度 2π j / n。
void u_real(const double* x, int n, double* Hr, double* Hi, Ws& ws, Trig tg) {
 if (n == 1) {
  Hr[0]= x[0], Hi[0]= 0.0;
  return;
 }
 if (n == 2) {
  Hr[0]= x[0] + x[1], Hi[0]= 0.0;
  Hr[1]= x[0] - x[1], Hi[1]= 0.0;
  return;
 }
 const int r= n >> 2, n2= n >> 1;  // n = 4r、even の長さ 2r
 const size_t save= ws.pos;
 double* e= ws.alloc(2 * r);
 for (int j= 0; j < 2 * r; ++j) e[j]= x[2 * j];
 const int eh= r + 1;
 double* Er= ws.alloc(eh), *Ei= ws.alloc(eh);
 u_real(e, n2, Er, Ei, ws, Trig{tg.c, tg.s, tg.stride << 1});
 double* p= ws.alloc(r), *q= ws.alloc(r);
 for (int j= 0; j < r; ++j) p[j]= x[4 * j + 1];
 q[0]= x[n - 1];
 for (int j= 1; j < r; ++j) q[j]= x[4 * j - 1];
 const int vh= r / 2 + 1;
 double* Br= ws.alloc(vh), *Bi= ws.alloc(vh), *Cr= ws.alloc(vh), *Ci= ws.alloc(vh);
 v_bc(p, q, r, Br, Bi, Cr, Ci, ws, tg);
 Hr[0]= Er[0] + Br[0], Hi[0]= 0.0;
 Hr[2 * r]= Er[0] - Br[0], Hi[2 * r]= 0.0;
 Hr[r]= Er[r], Hi[r]= Cr[0];
 for (int j= 1; j <= r / 2; ++j) {
  const double h= tg.c[j * tg.stride], sn= tg.s[j * tg.stride];
  const double t= sn / h;
  const double x1= Br[j], y1= -Ci[j];
  const double pr= h * (x1 + t * y1), qr= h * (y1 - t * x1);
  const double x2= Bi[j], y2= Cr[j];
  const double pi_= h * (x2 + t * y2), qi= h * (y2 - t * x2);
  const double er= Er[j], ei= Ei[j];
  const double erj= Er[r - j], eij= -Ei[r - j];
  Hr[j]= er + pr, Hi[j]= ei + pi_;
  Hr[j + r]= erj + qr, Hi[j + r]= eij + qi;
  Hr[2 * r - j]= er - pr, Hi[2 * r - j]= -(ei - pi_);
  Hr[r - j]= Er[r - j] - qr, Hi[r - j]= Ei[r - j] + qi;
 }
 ws.pos= save;
}

// 対の変換 V: 実数列 p, q (長さ r) の DFT の和と差の半分のスペクトル
//   B = DFT_r(p) + DFT_r(q)、C = DFT_r(p) - DFT_r(q)   (k = 0..r/2)
// tg は親 (長さ 4r) の角度 2π j / (4r)。
void v_bc(const double* p, const double* q, int r, double* Br, double* Bi, double* Cr, double* Ci, Ws& ws, Trig tg) {
 if (r == 1) {
  Br[0]= p[0] + q[0], Bi[0]= 0.0;
  Cr[0]= p[0] - q[0], Ci[0]= 0.0;
  return;
 }
 if (r == 2) {
  const double d0= p[0] + p[1], d1= p[0] - p[1];
  const double g0= q[0] + q[1], g1= q[0] - q[1];
  Br[0]= d0 + g0, Bi[0]= 0.0, Br[1]= d1 + g1, Bi[1]= 0.0;
  Cr[0]= d0 - g0, Ci[0]= 0.0, Cr[1]= d1 - g1, Ci[1]= 0.0;
  return;
 }
 const int s= r >> 2;  // r = 4s
 const size_t save= ws.pos;
 const Trig tl{tg.c, tg.s, tg.stride << 2};  // 長さ r の角度
 const int uh= s + 1, vh= s / 2 + 1;
 double* per= ws.alloc(uh), *pei= ws.alloc(uh);
 double* bpr= ws.alloc(vh), *bpi= ws.alloc(vh), *cpr= ws.alloc(vh), *cpi= ws.alloc(vh);
 {
  double* pe= ws.alloc(2 * s);
  for (int j= 0; j < 2 * s; ++j) pe[j]= p[2 * j];
  u_real(pe, 2 * s, per, pei, ws, Trig{tg.c, tg.s, tg.stride << 3});
  ws.pos-= 2 * s;
  double* p1= ws.alloc(s), *p3= ws.alloc(s);
  for (int j= 0; j < s; ++j) p1[j]= p[4 * j + 1];
  p3[0]= p[r - 1];
  for (int j= 1; j < s; ++j) p3[j]= p[4 * j - 1];
  v_bc(p1, p3, s, bpr, bpi, cpr, cpi, ws, tl);
  ws.pos-= 2 * s;
 }
 double* qer= ws.alloc(uh), *qei= ws.alloc(uh);
 double* bqr= ws.alloc(vh), *bqi= ws.alloc(vh), *cqr= ws.alloc(vh), *cqi= ws.alloc(vh);
 {
  double* qe= ws.alloc(2 * s);
  for (int j= 0; j < 2 * s; ++j) qe[j]= q[2 * j];
  u_real(qe, 2 * s, qer, qei, ws, Trig{tg.c, tg.s, tg.stride << 3});
  ws.pos-= 2 * s;
  double* q1= ws.alloc(s), *q3= ws.alloc(s);
  for (int j= 0; j < s; ++j) q1[j]= q[4 * j + 1];
  q3[0]= q[r - 1];
  for (int j= 1; j < s; ++j) q3[j]= q[4 * j - 1];
  v_bc(q1, q3, s, bqr, bqi, cqr, cqi, ws, tl);
  ws.pos-= 2 * s;
 }
 // 端点 k = 0, s, 2s
 Br[0]= (per[0] + qer[0]) + (bpr[0] + bqr[0]), Bi[0]= 0.0;
 Cr[0]= (per[0] - qer[0]) + (bpr[0] - bqr[0]), Ci[0]= 0.0;
 Br[s]= per[s] + qer[s], Bi[s]= cpr[0] + cqr[0];
 Cr[s]= per[s] - qer[s], Ci[s]= cpr[0] - cqr[0];
 Br[2 * s]= (per[0] + qer[0]) - (bpr[0] + bqr[0]), Bi[2 * s]= 0.0;
 Cr[2 * s]= (per[0] - qer[0]) - (bpr[0] - bqr[0]), Ci[2 * s]= 0.0;
 for (int j= 1; j <= s / 2; ++j) {
  const double h= tl.c[j * tl.stride], sn= tl.s[j * tl.stride];
  double SpR, SqR, DpR, DqR, SpI, SqI, DpI, DqI;
  rot_pair(bpr[j], -cpi[j], bqr[j], -cqi[j], h, sn, SpR, SqR, DpR, DqR);
  rot_pair(bpi[j], cpr[j], bqi[j], cqr[j], h, sn, SpI, SqI, DpI, DqI);
  const double epr= per[j] + qer[j], epi= pei[j] + qei[j];
  const double emr= per[j] - qer[j], emi= pei[j] - qei[j];
  Br[j]= epr + SpR, Bi[j]= epi + SpI;
  Cr[j]= emr + DpR, Ci[j]= emi + DpI;
  // j + s: E_{j+s} = conj(E_{s-j})
  const double er2= per[s - j] + qer[s - j], ei2= -(pei[s - j] + qei[s - j]);
  const double dr2= per[s - j] - qer[s - j], di2= -(pei[s - j] - qei[s - j]);
  Br[j + s]= er2 + SqR, Bi[j + s]= ei2 + SqI;
  Cr[j + s]= dr2 + DqR, Ci[j + s]= di2 + DqI;
  // 2s - j: conj((E_j + E'_j) - (P + P'))、s - j: (E_{s-j} + E'_{s-j}) - conj(Q + Q')
  Br[2 * s - j]= epr - SpR, Bi[2 * s - j]= -epi + SpI;
  Cr[2 * s - j]= emr - DpR, Ci[2 * s - j]= -emi + DpI;
  Br[s - j]= per[s - j] + qer[s - j] - SqR, Bi[s - j]= pei[s - j] + qei[s - j] + SqI;
  Cr[s - j]= per[s - j] - qer[s - j] - DqR, Ci[s - j]= pei[s - j] - qei[s - j] + DqI;
 }
 ws.pos= save;
}

// 複素 FFT: x = ar + i ai (長さ n) の DFT (全長) を返す。tg は長さ n の角度 2π j / n。
// 実部と虚部を別々の実 FFT にして、式 (12) で戻す。merge の回転は式 (13) で 2 つずつまとめる。
void r_cplx(const double* ar, const double* ai, int n, double* Xr, double* Xi, Ws& ws, Trig tg) {
 if (n == 1) {
  Xr[0]= ar[0], Xi[0]= ai[0];
  return;
 }
 if (n == 2) {
  Xr[0]= ar[0] + ar[1], Xi[0]= ai[0] + ai[1];
  Xr[1]= ar[0] - ar[1], Xi[1]= ai[0] - ai[1];
  return;
 }
 const int r= n >> 2, n2= n >> 1;
 const size_t save= ws.pos;
 const int eh= r + 1, vh= r / 2 + 1;
 double* Ear= ws.alloc(eh), *Eai= ws.alloc(eh);
 double* Bar= ws.alloc(vh), *Bai= ws.alloc(vh), *Car= ws.alloc(vh), *Cai= ws.alloc(vh);
 double* Ebr= ws.alloc(eh), *Ebi= ws.alloc(eh);
 double* Bbr= ws.alloc(vh), *Bbi= ws.alloc(vh), *Cbr= ws.alloc(vh), *Cbi= ws.alloc(vh);
 {
  double* e= ws.alloc(2 * r);
  for (int j= 0; j < 2 * r; ++j) e[j]= ar[2 * j];
  u_real(e, n2, Ear, Eai, ws, Trig{tg.c, tg.s, tg.stride << 1});
  for (int j= 0; j < 2 * r; ++j) e[j]= ai[2 * j];
  u_real(e, n2, Ebr, Ebi, ws, Trig{tg.c, tg.s, tg.stride << 1});
  ws.pos-= 2 * r;
  double* p1= ws.alloc(r), *p3= ws.alloc(r);
  for (int j= 0; j < r; ++j) p1[j]= ar[4 * j + 1];
  p3[0]= ar[n - 1];
  for (int j= 1; j < r; ++j) p3[j]= ar[4 * j - 1];
  v_bc(p1, p3, r, Bar, Bai, Car, Cai, ws, tg);
  for (int j= 0; j < r; ++j) p1[j]= ai[4 * j + 1];
  p3[0]= ai[n - 1];
  for (int j= 1; j < r; ++j) p3[j]= ai[4 * j - 1];
  v_bc(p1, p3, r, Bbr, Bbi, Cbr, Cbi, ws, tg);
  ws.pos-= 2 * r;
 }
 // 端点 k = 0, r, 2r
 Xr[0]= Ear[0] + Bar[0], Xi[0]= Ebr[0] + Bbr[0];
 Xr[2 * r]= Ear[0] - Bar[0], Xi[2 * r]= Ebr[0] - Bbr[0];
 Xr[r]= Ear[r] - Cbr[0], Xi[r]= Car[0] + Ebr[r];
 Xr[3 * r]= Ear[r] + Cbr[0], Xi[3 * r]= Ebr[r] - Car[0];
 for (int j= 1; j <= r / 2; ++j) {
  const double h= tg.c[j * tg.stride], sn= tg.s[j * tg.stride];
  // 式 (13) の 2 組: 1 つ目は (P.re, Q.re)、2 つ目は (P.im, Q.im)
  double Sx1, Sy1, Dx1, Dy1, Sx2, Sy2, Dx2, Dy2;
  rot_pair(Bar[j], -Cai[j], Bbi[j], Cbr[j], h, sn, Sx1, Sy1, Dx1, Dy1);
  rot_pair(Bai[j], Car[j], Bbr[j], -Cbi[j], h, sn, Sx2, Sy2, Dx2, Dy2);
  // k = j
  const double ear= Ear[j], eai= Eai[j], ebr= Ebr[j], ebi= Ebi[j];
  Xr[j]= ear - ebi + Dx1, Xi[j]= eai + ebr + Sx2;
  Xr[n - j]= ear + ebi + Sx1, Xi[n - j]= ebr - eai - Dx2;
  // k = j + r: E_{j+r} = conj(E_{r-j})
  const double ear2= Ear[r - j], eai2= -Eai[r - j], ebr2= Ebr[r - j], ebi2= -Ebi[r - j];
  Xr[j + r]= ear2 - ebi2 + Dy1, Xi[j + r]= eai2 + ebr2 + Sy2;
  Xr[n - j - r]= ear2 + ebi2 + Sy1, Xi[n - j - r]= ebr2 - eai2 - Dy2;
  // k = j + 2r
  Xr[j + 2 * r]= ear - ebi - Dx1, Xi[j + 2 * r]= eai + ebr - Sx2;
  Xr[n - j - 2 * r]= ear + ebi - Sx1, Xi[n - j - 2 * r]= ebr - eai + Dx2;
  // k = j + 3r
  Xr[j + 3 * r]= ear2 - ebi2 - Dy1, Xi[j + 3 * r]= eai2 + ebr2 - Sy2;
  Xr[n - j - 3 * r]= ear2 + ebi2 - Sy1, Xi[n - j - 3 * r]= ebr2 - eai2 + Dy2;
 }
 ws.pos= save;
}

#ifdef NEO_FFT_MEASURE
inline double measure_max_err= 0.0;
#endif
inline int ceil_pow2(int need) {
 int r= 8;
 while (r < need) r<<= 1;
 return r;
}

// 角度 2π j / R の表 (j = 0..R/2+1) を作る。1024 ごとの正確な表 (RT) に、2πb/R (< 2π/1024) の
// 小さい角のテイラー展開を掛けて 4 つずつ作る。漸化式のずれを溜めないよう、各値は掛け算だけで作る。
// j と R/2 - j の対称性 (cos(π-x) = -cos x、sin(π-x) = sin x) で後ろ半分は写す。
inline void build_trig(double* tc, double* ts, int bits) {
 using vd= __m256d;
 const int R= 1 << bits;
 const int cnt= R / 2 + 2;
 if (bits < 12) {
  for (int j= 0; j < cnt; ++j) root_pow(bits, u32(j), tc[j], ts[j]);
  return;
 }
 const int blk= 1 << (bits - 10);
 const double step= 2.0 * std::numbers::pi / double(R);
 const int half= R / 4;  // ここまで作って後ろは写す
 const vd vstep4= _mm256_set1_pd(4.0 * step);
 const vd vc24= _mm256_set1_pd(1.0 / 24.0), vc05= _mm256_set1_pd(-0.5);
 const vd vc120= _mm256_set1_pd(1.0 / 120.0), vc16= _mm256_set1_pd(-1.0 / 6.0), vone= _mm256_set1_pd(1.0);
 const int nblk= (half + blk) / blk;
 for (int a= 0; a < nblk; ++a) {
  const int j0= a * blk;
  const int lim= std::min(blk, std::max(0, half + 1 - j0));
  if (lim <= 0) break;
  const vd vCa= _mm256_set1_pd(RT.c[(2 * a) & (ROOT_N - 1)]), vSa= _mm256_set1_pd(RT.s[(2 * a) & (ROOT_N - 1)]);
  vd vx= _mm256_set_pd(3.0 * step, 2.0 * step, 1.0 * step, 0.0);
  int b= 0;
  for (; b + 4 <= lim; b+= 4) {
   const vd x2= _mm256_mul_pd(vx, vx);
   const vd x4= _mm256_mul_pd(x2, x2);
   const vd cx= _mm256_fmadd_pd(x4, vc24, _mm256_fmadd_pd(x2, vc05, vone));
   const vd sx= _mm256_mul_pd(vx, _mm256_fmadd_pd(x2, _mm256_fmadd_pd(x2, vc120, vc16), vone));
   const vd c= _mm256_fnmadd_pd(vSa, sx, _mm256_mul_pd(vCa, cx));
   const vd s= _mm256_fmadd_pd(vSa, cx, _mm256_mul_pd(vCa, sx));
   _mm256_storeu_pd(tc + j0 + b, c);
   _mm256_storeu_pd(ts + j0 + b, s);
   vx= _mm256_add_pd(vx, vstep4);
  }
  for (; b < lim; ++b) root_pow(bits, u32(j0 + b), tc[j0 + b], ts[j0 + b]);
 }
 // j > R/4: j' = R/2 - j から写す
 for (int j= half + 1; j < cnt; ++j) {
  const int jp= R / 2 - j;
  if (jp >= 0) tc[j]= -tc[jp], ts[j]= ts[jp];
  else root_pow(bits, u32(j), tc[j], ts[j]);
 }
}

// 実数列の逆変換: 半分のスペクトル H[0..R/2] (H = DFT_R(x), 長さ R の実数列 x) から x[0..R) を求める。
// 偶奇に分けると R/2 点の複素逆変換 1 本 (r_cplx の共役) になる。
// tg は長さ R の角度 (stride)。
void inv_real_half(const double* Hr, const double* Hi, int R, double* x, Ws& ws, Trig tg) {
 const int m= R >> 1;
 const double invm= 1.0 / double(m);
 const size_t save= ws.pos;
 double* Cr= ws.alloc(m), *Ci= ws.alloc(m);
 for (int k= 0; k < m; ++k) {
  const int km= (k == 0) ? m : m - k;
  const double hr= Hr[k], hi= Hi[k];
  const double gr= Hr[km], gi= -Hi[km];
  const double er= 0.5 * (hr + gr), ei= 0.5 * (hi + gi);
  const double ur= 0.5 * (hr - gr), ui= 0.5 * (hi - gi);
  // O_k = U * conj(ω_R^k)
  const double c= tg.c[k * tg.stride], s= -tg.s[k * tg.stride];
  const double orr= ur * c - ui * s, oi= ur * s + ui * c;
  Cr[k]= er - oi, Ci[k]= ei + orr;
 }
 // conj(C) を前方変換 (含む共役) → IDFT_m(C) = x_even + i x_odd
 for (int k= 0; k < m; ++k) Ci[k]= -Ci[k];
 double* Tr= ws.alloc(m), *Ti= ws.alloc(m);
 r_cplx(Cr, Ci, m, Tr, Ti, ws, Trig{tg.c, tg.s, tg.stride << 1});
 for (int l= 0; l < m; ++l) {
  x[2 * l]= Tr[l] * invm;
  x[2 * l + 1]= -Ti[l] * invm;
 }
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
 const int tcnt= R / 2 + 2;
 std::vector<double> tc(tcnt), ts(tcnt);
 build_trig(tc.data(), ts.data(), bits);
 const Trig tg{tc.data(), ts.data(), 1};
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
 const size_t pool_size= (size_t)R * (nseq + 16) + 16384;
 std::unique_ptr<double[]> pool(new double[pool_size]);
 Ws ws{pool.get(), 0, pool_size};
 // 入力を r^{i+1} でひねり、符号つきの桁 (lo, hi) に分ける。
 std::vector<double> digs((size_t)nseq * R);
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
 std::vector<double> spec((size_t)nseq * 2 * hs);
 auto untangle= [&](const double* Xr, const double* Xi, double* Sr, double* Si, double* Tr, double* Ti) {
  for (int k= 0; k < hs; ++k) {
   const int rk= (k == 0) ? 0 : R - k;
   const double xr= Xr[k], xi= Xi[k], gr= Xr[rk], gi= -Xi[rk];
   Sr[k]= 0.5 * (xr + gr), Si[k]= 0.5 * (xi + gi);
   Tr[k]= 0.5 * (xi - gi), Ti[k]= -0.5 * (xr - gr);
  }
 };
 {
  std::vector<double> Xr(R), Xi(R);
  for (int p= 0; p < nseq; p+= 2) {
   r_cplx(digs.data() + (size_t)p * R, digs.data() + (size_t)(p + 1) * R, R, Xr.data(), Xi.data(), ws, tg);
   double* S0r= spec.data() + (size_t)p * 2 * hs, *S0i= S0r + hs;
   double* S1r= spec.data() + (size_t)(p + 1) * 2 * hs, *S1i= S1r + hs;
   untangle(Xr.data(), Xi.data(), S0r, S0i, S1r, S1i);
  }
 }
 // 点ごとの積: 3 本の半分のスペクトル (ll, cross, hh)。
 std::vector<double> Pll(2 * hs), Pcr(2 * hs), Phh(2 * hs);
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
 std::vector<double> xlo(R), xcross(R), xhi(R);
 inv_real_half(Pll.data(), Pll.data() + hs, R, xlo.data(), ws, tg);
 inv_real_half(Pcr.data(), Pcr.data() + hs, R, xcross.data(), ws, tg);
 inv_real_half(Phh.data(), Phh.data() + hs, R, xhi.data(), ws, tg);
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
 const int tcnt= R / 2 + 2;
 std::vector<double> tc(tcnt), ts(tcnt);
 build_trig(tc.data(), ts.data(), bits);
 const Trig tg{tc.data(), ts.data(), 1};
 const size_t pool_size= (size_t)R * (2 * ND + 12) + 16384;
 std::unique_ptr<double[]> pool(new double[pool_size]);
 Ws ws{pool.get(), 0, pool_size};
 std::vector<double> digs((size_t)(same ? ND : 2 * ND) * R);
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
 std::vector<double> spec((size_t)nseq * 2 * hs);
 for (int p= 0; p < nseq; p+= 2) {
  const double* x0= digs.data() + (size_t)p * R;
  double* S0r= spec.data() + (size_t)p * 2 * hs, *S0i= S0r + hs;
  if (p + 1 < nseq) {
   const double* x1= digs.data() + (size_t)(p + 1) * R;
   std::vector<double> Xr(R), Xi(R);
   r_cplx(x0, x1, R, Xr.data(), Xi.data(), ws, tg);
   double* S1r= spec.data() + (size_t)(p + 1) * 2 * hs, *S1i= S1r + hs;
   for (int k= 0; k < hs; ++k) {
    const int rk= (k == 0) ? 0 : R - k;
    const double xr= Xr[k], xi= Xi[k], gr= Xr[rk], gi= -Xi[rk];
    S0r[k]= 0.5 * (xr + gr), S0i[k]= 0.5 * (xi + gi);
    S1r[k]= 0.5 * (xi - gi), S1i[k]= -0.5 * (xr - gr);
   }
  } else {
   u_real(x0, R, S0r, S0i, ws, tg);
  }
 }
 // 積: C_z = Σ_{i+j=z} S_i S_j (same は順序つき)、一般は A と B の積。
 std::vector<double> prod((size_t)ND * 2 * hs);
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
  inv_real_half(prod.data() + (size_t)z * 2 * hs, prod.data() + (size_t)z * 2 * hs + hs, R,
                digs.data() + (size_t)z * R, ws, tg);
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
