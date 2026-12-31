#pragma once
// gen740 の Reflect (2026-12-28 の論文) の形の複素 FFT を、complex_fft.hpp と同じ in-place の形に組み替えた比べる用の核。
// 順変換は DIF、入れ替わった順のまま点ごとの積、逆変換は DIT という形にする。
// 順変換 dif_R は reflect_fft.hpp の DIT の回路 (r_cplx) の転置 (J T J) を、同じ配列の中で in-place に回す。
// 逆変換 dit_R は dif_R の随伴で、children の随伴から先に回す (DIT の向き)。
// DIF の出力は DFT の値がスロットの入れ替えと符号つきで並ぶ。
// 畳み込みは reflect_fft.hpp と同じく、2 本の実数列を複素 1 本に詰めて dif_R し、式 (12) の untangle で 2 本の半分のスペクトル (compact) に分ける。
// 点ごとに掛けたあと、untangle の逆と dit_R で戻す。
// 畳み込みは巡回 (x^R - 1) で、R は n + m - 1 以上 (split_mod と single_u64 の桁の分け方は reflect_fft.hpp と同じ)。
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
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

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#define NEO_REFLECT_DIF_GCC_OPTS 1
#endif

namespace reflect_dif_internal {
using u32= unsigned;
using u64= unsigned long long;
using i64= long long;
using i128= __int128;
using u128= unsigned __int128;

constexpr int MAX_BITS= 21;
constexpr int MAX_LEN= 1 << 21;
constexpr int MOD_SINGLE= 1 << 20;
constexpr int U64_SINGLE= 1 << 17;
constexpr int NAIVE_MIN= 200;
constexpr long long NAIVE_TERMS= 1 << 22;
constexpr double SQ2= 0.70710678118654752440084436210485;

using Vec= std::vector<double, alloc_internal::MmapAllocNoInit<double, std::size_t(1) << 20>>;
using vd= __m256d;
[[gnu::always_inline]] inline vd vld(const double* p) { return _mm256_loadu_pd(p); }
[[gnu::always_inline]] inline void vst(double* p, vd v) { _mm256_storeu_pd(p, v); }
[[gnu::always_inline]] inline vd vrev(vd a) { return _mm256_permute4x64_pd(a, 0x1B); }
[[gnu::always_inline]] inline vd vadd(vd a, vd b) { return _mm256_add_pd(a, b); }
[[gnu::always_inline]] inline vd vsub(vd a, vd b) { return _mm256_sub_pd(a, b); }
[[gnu::always_inline]] inline vd vmul(vd a, vd b) { return _mm256_mul_pd(a, b); }
[[gnu::always_inline]] inline vd vneg(vd a) { return _mm256_sub_pd(_mm256_setzero_pd(), a); }
[[gnu::always_inline]] inline vd vfma(vd a, vd b, vd c) { return _mm256_fmadd_pd(a, b, c); }
[[gnu::always_inline]] inline vd vfnma(vd a, vd b, vd c) { return _mm256_fnmadd_pd(a, b, c); }
[[gnu::always_inline]] inline vd vfms(vd a, vd b, vd c) { return _mm256_fmsub_pd(a, b, c); }

// 向きつきの流れ: 方向 D = +1 なら base + off + j から 4 つ昇順、D = -1 なら base + off - j から 4 つ降順。
template <int D> [[gnu::always_inline]] inline vd dld(const double* base, int off, int j) {
 if constexpr (D > 0) return _mm256_loadu_pd(base + off + j);
 else return _mm256_permute4x64_pd(_mm256_loadu_pd(base + off - j - 3), 0x1B);
}
template <int D> [[gnu::always_inline]] inline void dst(double* base, int off, int j, vd v) {
 if constexpr (D > 0) _mm256_storeu_pd(base + off + j, v);
 else _mm256_storeu_pd(base + off - j - 3, _mm256_permute4x64_pd(v, 0x1B));
}
// 4 点ブロック (stride = r か s) の 4 つのスロット (a+j, a+D(stride-j), a+D(stride+j), a+D(2*stride-j)) に書く。
template <int D> [[gnu::always_inline]] inline void w4(double* mem, int a, int stride, int j, vd o0, vd o1, vd o2, vd o3) {
 dst<D>(mem, a, j, o0);
 dst<-D>(mem, a + D * stride, j, o1);
 dst<D>(mem, a + D * stride, j, o2);
 dst<-D>(mem, a + 2 * D * stride, j, o3);
}
// 8 点ブロックのスロット (a+D*k の k = j, r-j, r+j, 2r-j, 2r+j, 3r-j, 3r+j, 4r-j) に書く。
template <int D> [[gnu::always_inline]] inline void w8(double* mem, int a, int stride, int j, vd o0, vd o1, vd o2, vd o3, vd o4,
                                                        vd o5, vd o6, vd o7) {
 dst<D>(mem, a, j, o0);
 dst<-D>(mem, a + D * stride, j, o1);
 dst<D>(mem, a + D * stride, j, o2);
 dst<-D>(mem, a + 2 * D * stride, j, o3);
 dst<D>(mem, a + 2 * D * stride, j, o4);
 dst<-D>(mem, a + 3 * D * stride, j, o5);
 dst<D>(mem, a + 3 * D * stride, j, o6);
 dst<-D>(mem, a + 4 * D * stride, j, o7);
}

// rc: re ブロックの回転 (c x + s y, s x - c y)。rr: im ブロックの回転 (c x + s y, -s x + c y)。
[[gnu::always_inline]] inline void rc4(vd& x, vd& y, vd c, vd s) {
 const vd nx= vfma(s, y, vmul(c, x)), ny= vfms(s, x, vmul(c, y));
 x= nx, y= ny;
}
[[gnu::always_inline]] inline void rr4(vd& x, vd& y, vd c, vd s) {
 const vd nx= vfma(s, y, vmul(c, x)), ny= vfnma(s, x, vmul(c, y));
 x= nx, y= ny;
}
[[gnu::always_inline]] inline void rc1(double& x, double& y, double c, double s) {
 const double nx= c * x + s * y, ny= s * x - c * y;
 x= nx, y= ny;
}
[[gnu::always_inline]] inline void rr1(double& x, double& y, double c, double s) {
 const double nx= c * x + s * y, ny= -s * x + c * y;
 x= nx, y= ny;
}

inline int ceil_pow2(int need) {
 int r= 8;
 while (r < need) r<<= 1;
 return r;
}

// 角度 2π j / 2^k の表 c[k][j], s[k][j] (j = 0..2^{k-3}+3)。
// k >= 10 は 2048 ごとの正確な表 RT と、小さい角のテイラー展開で 4 つずつ作る。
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

struct TrigTables {
 std::vector<double> pool;
 const double* tc[MAX_BITS + 1]{};
 const double* ts[MAX_BITS + 1]{};
 void build(int bits) {
  size_t total= 0;
  for (int k= 3; k <= bits; ++k) total+= 2 * (size_t)((1 << (k - 3)) + 4);
  pool.assign(total, 0.0);
  double* p= pool.data();
  for (int k= 3; k <= bits; ++k) {
   const int cnt= (1 << (k - 3)) + 4;
   double* c= p;
   p+= cnt;
   double* s= p;
   p+= cnt;
   tc[k]= c, ts[k]= s;
   if (k < 10) {
    for (int j= 0; j < cnt; ++j) {
     const double a= 2.0 * std::numbers::pi * j / double(1 << k);
     c[j]= std::cos(a), s[j]= std::sin(a);
    }
   } else {
    const int blk= 1 << (k - 10);
    const double step= 2.0 * std::numbers::pi / double(1 << k);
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
      const vd x2= vmul(vx, vx);
      const vd cx= vfma(vmul(x2, x2), vc24, vfma(x2, vc05, vone));
      const vd sx= vmul(vx, vfma(x2, vfma(x2, vc120, vc16), vone));
      vst(c + j0 + b, vfnma(vSa, sx, vmul(vCa, cx)));
      vst(s + j0 + b, vfma(vSa, cx, vmul(vCa, sx)));
      vx= vadd(vx, vstep4);
     }
     for (; b < lim; ++b) {
      const double x= step * double(b);
      const double x2= x * x;
      const double cx= 1.0 + x2 * (-0.5 + x2 * (1.0 / 24.0));
      const double sx= x * (1.0 + x2 * (-1.0 / 6.0 + x2 * (1.0 / 120.0)));
      c[j0 + b]= RT.c[ridx] * cx - RT.s[ridx] * sx;
      s[j0 + b]= RT.s[ridx] * cx + RT.c[ridx] * sx;
     }
    }
   }
  }
 }
};

void dif_U(double* mem, int n, int aR, int sR, int r0, int aI, int sI, const TrigTables& T);
void dif_V(double* mem, int r, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi,
           const TrigTables& T);
void dif_R(double* mem, int n, int aR, int sR, int aI, int sI, const TrigTables& T);
void dit_U(double* mem, int n, int aR, int sR, int r0, int aI, int sI, const TrigTables& T);
void dit_V(double* mem, int r, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi,
           const TrigTables& T);
void dit_R(double* mem, int n, int aR, int sR, int aI, int sI, const TrigTables& T);

// 小さなノードはテンプレートで展開する (段の添字と表の添字をコンパイル時に決め、関数呼び出しを減らす)。
// NN = 0 はサイズを実行時に受け取る普通の再帰、NN > 0 はサイズ NN の葉。
template <int NN, int SR, int SI>
inline void dif_U_t(double* mem, int n_in, int aR, int r0, int aI, const TrigTables& T);
template <int NN, int SR, int SI>
inline void dif_V_t(double* mem, int r_in, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T);
template <int SR, int SI> inline void dif_R_t(double* mem, int n, int aR, int aI, const TrigTables& T);
template <int NN, int SR, int SI>
inline void dit_U_t(double* mem, int n_in, int aR, int r0, int aI, const TrigTables& T);
template <int NN, int SR, int SI>
inline void dit_V_t(double* mem, int r_in, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T);
template <int SR, int SI> inline void dit_R_t(double* mem, int n, int aR, int aI, const TrigTables& T);
template <int SR, int SI> inline void dif_U_disp(double* mem, int n, int aR, int r0, int aI, const TrigTables& T);
template <int SR, int SI>
inline void dif_V_disp(double* mem, int r, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T);
template <int SR, int SI> inline void dit_U_disp(double* mem, int n, int aR, int r0, int aI, const TrigTables& T);
template <int SR, int SI>
inline void dit_V_disp(double* mem, int r, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T);
// ============================== 順変換 (dif) ==============================
template <int SR> [[gnu::always_inline]] inline void u_int_re(double* mem, int aR, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd A= dld<SR>(mem, aR, j), B= dld<-SR>(mem, aR + SR * r, j), C= dld<SR>(mem, aR + SR * r, j),
           D= dld<-SR>(mem, aR + 2 * SR * r, j);
  vd x= vsub(A, D), y= vsub(B, C);
  rc4(x, y, c, s);
  w4<SR>(mem, aR, r, j, vadd(A, D), vadd(B, C), x, y);
 }
 auto one = [&](int j) {
  const double c= tc[j], s= ts[j];
  const int pj= aR + SR * j, prj= aR + SR * (r - j), prj2= aR + SR * (r + j), p2rj= aR + SR * (2 * r - j);
  const double A= mem[pj], B= mem[prj], C= mem[prj2], D= mem[p2rj];
  double x= A - D, y= B - C;
  rc1(x, y, c, s);
  mem[pj]= A + D;
  mem[prj]= B + C;
  mem[prj2]= x;
  mem[p2rj]= y;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int SI> [[gnu::always_inline]] inline void u_int_im(double* mem, int aI, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd A= dld<SI>(mem, aI, j), B= dld<-SI>(mem, aI + SI * r, j), C= dld<SI>(mem, aI + SI * r, j),
           D= dld<-SI>(mem, aI + 2 * SI * r, j);
  vd x= vadd(A, D), y= vneg(vadd(B, C));
  rr4(x, y, c, s);
  w4<SI>(mem, aI, r, j, vsub(A, D), vsub(B, C), x, y);
 }
 auto one = [&](int j) {
  const double c= tc[j], s= ts[j];
  const int qj= aI + SI * j, qrj= aI + SI * (r - j), qrj2= aI + SI * (r + j), q2rj= aI + SI * (2 * r - j);
  const double A= mem[qj], B= mem[qrj], C= mem[qrj2], D= mem[q2rj];
  double x= A + D, y= -(B + C);
  rr1(x, y, c, s);
  mem[qj]= A - D;
  mem[qrj]= B - C;
  mem[qrj2]= x;
  mem[q2rj]= y;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int NN, int SR, int SI>
inline void dif_U_t(double* mem, int n_in, int aR, int r0, int aI, const TrigTables& T) {
 const int n= NN ? NN : n_in;
 constexpr int sR= SR, sI= SI;
 if (n == 2) {
  const int p0= r0, p1= aR + sR;
  const double A= mem[p0], B= mem[p1];
  mem[p0]= A + B;
  mem[p1]= A - B;
  return;
 }
 const int r= n >> 2, k= __builtin_ctz(unsigned(n));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 const int jend= r / 2 - 1;
 if (jend >= 1) {
  if (sR > 0) u_int_re<1>(mem, aR, r, tc, ts, jend);
  else u_int_re<-1>(mem, aR, r, tc, ts, jend);
  if (sI > 0) u_int_im<1>(mem, aI, r, tc, ts, jend);
  else u_int_im<-1>(mem, aI, r, tc, ts, jend);
 }
 if (r >= 2) {
  const int j0= r / 2;
  const int pj= aR + sR * j0, p2rj= aR + sR * (2 * r - j0);
  const double A= mem[pj], D= mem[p2rj];
  const int qj= aI + sI * j0, q2rj= aI + sI * (2 * r - j0);
  const double A2= mem[qj], D2= mem[q2rj];
  mem[pj]= A + D;
  mem[p2rj]= SQ2 * (A - D);
  mem[qj]= A2 - D2;
  mem[q2rj]= -SQ2 * (A2 + D2);
 }
 {
  const int p0= r0, p2r= aR + sR * (2 * r);
  const double A= mem[p0], D= mem[p2r];
  mem[p0]= A + D;
  mem[p2r]= A - D;
 }
 mem[aI + sI * r]= -mem[aI + sI * r];
 if constexpr (NN != 0) {
  dif_U_t<NN / 2, SR, SI>(mem, 0, aR, r0, aI, T);
  dif_V_t<NN / 4, SR, SI>(mem, 0, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                          aR + 2 * sR * r, T);
 } else {
  dif_U_disp<SR, SI>(mem, n >> 1, aR, r0, aI, T);
  dif_V_disp<SR, SI>(mem, r, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                     aR + 2 * sR * r, T);
 }
}

template <int SB, int SC> [[gnu::always_inline]] inline void v_int_re(double* mem, int aBr, int aCr, int s, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd A= dld<SB>(mem, aBr, j), B= dld<-SB>(mem, aBr + SB * s, j), C= dld<SB>(mem, aBr + SB * s, j),
           D= dld<-SB>(mem, aBr + 2 * SB * s, j);
  const vd A2= dld<SC>(mem, aCr, j), B2= dld<-SC>(mem, aCr + SC * s, j), C2= dld<SC>(mem, aCr + SC * s, j),
           D2= dld<-SC>(mem, aCr + 2 * SC * s, j);
  const vd AD= vadd(A, D), BC= vadd(B, C), AD2= vadd(A2, D2), BC2= vadd(B2, C2);
  vd U= vadd(vsub(A, D), vsub(A2, D2)), V= vadd(vsub(B, C), vsub(B2, C2));
  rc4(U, V, c, sn);
  w4<SB>(mem, aBr, s, j, vadd(AD, AD2), vadd(BC, BC2), U, V);
  U= vsub(vsub(A, D), vsub(A2, D2));
  V= vsub(vsub(B, C), vsub(B2, C2));
  rc4(U, V, c, sn);
  w4<SC>(mem, aCr, s, j, vsub(AD, AD2), vsub(BC, BC2), U, V);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int i1= aBr + SB * j, i2= aBr + SB * (s - j), i3= aBr + SB * (s + j), i4= aBr + SB * (2 * s - j);
  const double A= mem[i1], B= mem[i2], C= mem[i3], D= mem[i4];
  const int j1= aCr + SC * j, j2= aCr + SC * (s - j), j3= aCr + SC * (s + j), j4= aCr + SC * (2 * s - j);
  const double A2= mem[j1], B2= mem[j2], C2= mem[j3], D2= mem[j4];
  double x= (A - D) + (A2 - D2), y= (B - C) + (B2 - C2);
  rc1(x, y, c, sn);
  mem[i3]= x;
  mem[i4]= y;
  x= (A - D) - (A2 - D2);
  y= (B - C) - (B2 - C2);
  rc1(x, y, c, sn);
  mem[j3]= x;
  mem[j4]= y;
  mem[i1]= (A + D) + (A2 + D2);
  mem[i2]= (B + C) + (B2 + C2);
  mem[j1]= (A + D) - (A2 + D2);
  mem[j2]= (B + C) - (B2 + C2);
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int SB, int SC> [[gnu::always_inline]] inline void v_int_im(double* mem, int aBi, int aCi, int s, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd A= dld<SB>(mem, aBi, j), B= dld<-SB>(mem, aBi + SB * s, j), C= dld<SB>(mem, aBi + SB * s, j),
           D= dld<-SB>(mem, aBi + 2 * SB * s, j);
  const vd A2= dld<SC>(mem, aCi, j), B2= dld<-SC>(mem, aCi + SC * s, j), C2= dld<SC>(mem, aCi + SC * s, j),
           D2= dld<-SC>(mem, aCi + 2 * SC * s, j);
  const vd AD= vadd(A, D), BC= vadd(B, C), AD2= vadd(A2, D2), BC2= vadd(B2, C2);
  vd x= vadd(AD, AD2), y= vneg(vadd(BC, BC2));
  rr4(x, y, c, sn);
  w4<SB>(mem, aBi, s, j, vadd(vsub(A, D), vsub(A2, D2)), vadd(vsub(B, C), vsub(B2, C2)), x, y);
  x= vsub(AD, AD2);
  y= vneg(vsub(BC, BC2));
  rr4(x, y, c, sn);
  w4<SC>(mem, aCi, s, j, vsub(vsub(A, D), vsub(A2, D2)), vsub(vsub(B, C), vsub(B2, C2)), x, y);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int i1= aBi + SB * j, i2= aBi + SB * (s - j), i3= aBi + SB * (s + j), i4= aBi + SB * (2 * s - j);
  const double A= mem[i1], B= mem[i2], C= mem[i3], D= mem[i4];
  const int j1= aCi + SC * j, j2= aCi + SC * (s - j), j3= aCi + SC * (s + j), j4= aCi + SC * (2 * s - j);
  const double A2= mem[j1], B2= mem[j2], C2= mem[j3], D2= mem[j4];
  double x= (A + D) + (A2 + D2), y= -((B + C) + (B2 + C2));
  rr1(x, y, c, sn);
  mem[i3]= x;
  mem[i4]= y;
  x= (A + D) - (A2 + D2);
  y= -((B + C) - (B2 + C2));
  rr1(x, y, c, sn);
  mem[j3]= x;
  mem[j4]= y;
  mem[i1]= (A - D) + (A2 - D2);
  mem[i2]= (B - C) + (B2 - C2);
  mem[j1]= (A - D) - (A2 - D2);
  mem[j2]= (B - C) - (B2 - C2);
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int NN, int SR, int SI>
inline void dif_V_t(double* mem, int r_in, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T) {
 const int r= NN ? NN : r_in;
 constexpr int sBr= SR, sBi= SI, sCr= -SI, sCi= -SR;
 if (r == 1) {
  const double A= mem[r0B], B= mem[r0C];
  mem[r0B]= A + B;
  mem[r0C]= A - B;
  return;
 }
 if (r == 2) {
  const int p1= aBr + sBr, p2= aCr + sCr;
  const double A= mem[r0B], B1= mem[p1], C0= mem[r0C], C1= mem[p2];
  mem[r0B]= A + B1 + C0 + C1;
  mem[p1]= A - B1 + C0 - C1;
  mem[r0C]= A + B1 - C0 - C1;
  mem[p2]= A - B1 - C0 + C1;
  return;
 }
 const int s= r >> 2, k= __builtin_ctz(unsigned(r));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 const int jend= s / 2 - 1;
 if (jend >= 1) {
  if (sBr > 0) {
   if (sCr > 0) v_int_re<1, 1>(mem, aBr, aCr, s, tc, ts, jend);
   else v_int_re<1, -1>(mem, aBr, aCr, s, tc, ts, jend);
  } else {
   if (sCr > 0) v_int_re<-1, 1>(mem, aBr, aCr, s, tc, ts, jend);
   else v_int_re<-1, -1>(mem, aBr, aCr, s, tc, ts, jend);
  }
  if (sBi > 0) {
   if (sCi > 0) v_int_im<1, 1>(mem, aBi, aCi, s, tc, ts, jend);
   else v_int_im<1, -1>(mem, aBi, aCi, s, tc, ts, jend);
  } else {
   if (sCi > 0) v_int_im<-1, 1>(mem, aBi, aCi, s, tc, ts, jend);
   else v_int_im<-1, -1>(mem, aBi, aCi, s, tc, ts, jend);
  }
 }
 if (s >= 2) {
  const int j0= s / 2;
  {
   const int i1= aBr + sBr * j0, i4= aBr + sBr * (2 * s - j0);
   const int j1= aCr + sCr * j0, j4= aCr + sCr * (2 * s - j0);
   const double A= mem[i1], D= mem[i4], A2= mem[j1], D2= mem[j4];
   mem[i1]= A + D + A2 + D2;
   mem[i4]= SQ2 * (A - D + A2 - D2);
   mem[j1]= A + D - A2 - D2;
   mem[j4]= SQ2 * (A - D - A2 + D2);
  }
  {
   const int i1= aBi + sBi * j0, i4= aBi + sBi * (2 * s - j0);
   const int j1= aCi + sCi * j0, j4= aCi + sCi * (2 * s - j0);
   const double A= mem[i1], D= mem[i4], A2= mem[j1], D2= mem[j4];
   mem[i1]= A - D + A2 - D2;
   mem[i4]= -SQ2 * (A + D + A2 + D2);
   mem[j1]= A - D - A2 + D2;
   mem[j4]= -SQ2 * (A + D - A2 - D2);
  }
 }
 {
  const int i1= r0B, i2= aBr + sBr * (2 * s), j1= r0C, j2= aCr + sCr * (2 * s);
  const double A= mem[i1], B= mem[i2], A2= mem[j1], B2= mem[j2];
  mem[i1]= A + B + A2 + B2;
  mem[i2]= A - B + A2 - B2;
  mem[j1]= A + B - A2 - B2;
  mem[j2]= A - B - A2 + B2;
 }
 {
  const int i1= aBr + sBr * s, j1= aCr + sCr * s;
  const double A= mem[i1], A2= mem[j1];
  mem[i1]= A + A2;
  mem[j1]= A - A2;
 }
 {
  const int i1= aBi + sBi * s, j1= aCi + sCi * s;
  const double A= mem[i1], A2= mem[j1];
  mem[i1]= -(A + A2);
  mem[j1]= -(A - A2);
 }
 if constexpr (NN != 0) {
  dif_U_t<NN / 2, SR, SI>(mem, 0, aBr, r0B, aBi, T);
  dif_V_t<NN / 4, SR, SI>(mem, 0, aBr + sBr * s, aBr + 2 * sBr * s, aBi + sBi * s, aBi + 2 * sBi * s, aBi + sBi * s,
                          aBr + 2 * sBr * s, T);
  dif_U_t<NN / 2, -SI, -SR>(mem, 0, aCr, r0C, aCi, T);
  dif_V_t<NN / 4, -SI, -SR>(mem, 0, aCr + sCr * s, aCr + 2 * sCr * s, aCi + sCi * s, aCi + 2 * sCi * s,
                            aCi + sCi * s, aCr + 2 * sCr * s, T);
 } else {
  dif_U_disp<SR, SI>(mem, r >> 1, aBr, r0B, aBi, T);
  dif_V_disp<SR, SI>(mem, s, aBr + sBr * s, aBr + 2 * sBr * s, aBi + sBi * s, aBi + 2 * sBi * s, aBi + sBi * s,
                     aBr + 2 * sBr * s, T);
  dif_U_disp<-SI, -SR>(mem, r >> 1, aCr, r0C, aCi, T);
  dif_V_disp<-SI, -SR>(mem, s, aCr + sCr * s, aCr + 2 * sCr * s, aCi + sCi * s, aCi + 2 * sCi * s, aCi + sCi * s,
                       aCr + 2 * sCr * s, T);
 }
}

template <int SR> [[gnu::always_inline]] inline void r_int_re(double* mem, int aR, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd a0= dld<SR>(mem, aR, j), a1= dld<-SR>(mem, aR + SR * r, j), a2= dld<SR>(mem, aR + SR * r, j),
           a3= dld<-SR>(mem, aR + 2 * SR * r, j), a4= dld<SR>(mem, aR + 2 * SR * r, j),
           a5= dld<-SR>(mem, aR + 3 * SR * r, j), a6= dld<SR>(mem, aR + 3 * SR * r, j),
           a7= dld<-SR>(mem, aR + 4 * SR * r, j);
  const vd P= vadd(vadd(a0, a3), vadd(a4, a7));
  const vd Q= vadd(vadd(a1, a2), vadd(a5, a6));
  vd U= vadd(vsub(a0, a3), vsub(a7, a4));
  vd V= vadd(vsub(a1, a2), vsub(a6, a5));
  const vd nW= vsub(vadd(a3, a7), vadd(a0, a4));
  const vd nX= vsub(vadd(a2, a6), vadd(a1, a5));
  vd nY= vsub(vadd(a4, a7), vadd(a0, a3));
  vd Z= vsub(vadd(a1, a2), vadd(a5, a6));
  rc4(U, V, c, s);
  rr4(nY, Z, c, s);
  w8<SR>(mem, aR, r, j, P, Q, U, V, nW, nX, nY, Z);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int idx[8]= {aR + SR * j, aR + SR * (r - j), aR + SR * (r + j), aR + SR * (2 * r - j),
                     aR + SR * (2 * r + j), aR + SR * (3 * r - j), aR + SR * (3 * r + j), aR + SR * (4 * r - j)};
  double a[8];
  for (int i= 0; i < 8; ++i) a[i]= mem[idx[i]];
  const double P= a[0] + a[3] + a[4] + a[7];
  const double Q= a[1] + a[2] + a[5] + a[6];
  double U= a[0] - a[3] - a[4] + a[7];
  double V= a[1] - a[2] - a[5] + a[6];
  const double W= a[0] - a[3] + a[4] - a[7];
  const double X= a[1] - a[2] + a[5] - a[6];
  double Y= -(a[0] + a[3] - a[4] - a[7]);
  double Z= a[1] + a[2] - a[5] - a[6];
  rc1(U, V, c, sn);
  rr1(Y, Z, c, sn);
  mem[idx[0]]= P;
  mem[idx[1]]= Q;
  mem[idx[2]]= U;
  mem[idx[3]]= V;
  mem[idx[4]]= -W;
  mem[idx[5]]= -X;
  mem[idx[6]]= Y;
  mem[idx[7]]= Z;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int SI> [[gnu::always_inline]] inline void r_int_im(double* mem, int aI, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd a0= dld<SI>(mem, aI, j), a1= dld<-SI>(mem, aI + SI * r, j), a2= dld<SI>(mem, aI + SI * r, j),
           a3= dld<-SI>(mem, aI + 2 * SI * r, j), a4= dld<SI>(mem, aI + 2 * SI * r, j),
           a5= dld<-SI>(mem, aI + 3 * SI * r, j), a6= dld<SI>(mem, aI + 3 * SI * r, j),
           a7= dld<-SI>(mem, aI + 4 * SI * r, j);
  const vd P= vadd(vadd(a0, a3), vadd(a4, a7));
  const vd Q= vadd(vadd(a1, a2), vadd(a5, a6));
  vd U= vadd(vsub(a0, a3), vsub(a7, a4));
  vd V= vadd(vsub(a1, a2), vsub(a6, a5));
  const vd W= vsub(vadd(a0, a4), vadd(a3, a7));
  const vd X= vsub(vadd(a1, a5), vadd(a2, a6));
  vd Y= vsub(vadd(a0, a3), vadd(a4, a7));
  vd nZ= vsub(vadd(a5, a6), vadd(a1, a2));
  rr4(Y, nZ, c, s);
  rc4(U, V, c, s);
  w8<SI>(mem, aI, r, j, W, X, Y, nZ, P, Q, U, V);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int idx[8]= {aI + SI * j, aI + SI * (r - j), aI + SI * (r + j), aI + SI * (2 * r - j),
                     aI + SI * (2 * r + j), aI + SI * (3 * r - j), aI + SI * (3 * r + j), aI + SI * (4 * r - j)};
  double a[8];
  for (int i= 0; i < 8; ++i) a[i]= mem[idx[i]];
  const double P= a[0] + a[3] + a[4] + a[7];
  const double Q= a[1] + a[2] + a[5] + a[6];
  double U= a[0] - a[3] - a[4] + a[7];
  double V= a[1] - a[2] - a[5] + a[6];
  const double W= a[0] - a[3] + a[4] - a[7];
  const double X= a[1] - a[2] + a[5] - a[6];
  double Y= a[0] + a[3] - a[4] - a[7];
  double Z= -(a[1] + a[2] - a[5] - a[6]);
  rr1(Y, Z, c, sn);
  rc1(U, V, c, sn);
  mem[idx[0]]= W;
  mem[idx[1]]= X;
  mem[idx[2]]= Y;
  mem[idx[3]]= Z;
  mem[idx[4]]= P;
  mem[idx[5]]= Q;
  mem[idx[6]]= U;
  mem[idx[7]]= V;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int SR, int SI>
inline void dif_R_t(double* mem, int n, int aR, int aI, const TrigTables& T) {
 constexpr int sR= SR, sI= SI;
 if (n == 2) {
  {
   const int p0= aR, p1= aR + sR;
   const double A= mem[p0], B= mem[p1];
   mem[p0]= A + B;
   mem[p1]= A - B;
  }
  {
   const int p0= aI, p1= aI + sI;
   const double A= mem[p0], B= mem[p1];
   mem[p0]= A + B;
   mem[p1]= A - B;
  }
  return;
 }
 const int r= n >> 2, k= __builtin_ctz(unsigned(n));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 const int jend= r / 2 - 1;
 if (jend >= 1) {
  if (sR > 0) r_int_re<1>(mem, aR, r, tc, ts, jend);
  else r_int_re<-1>(mem, aR, r, tc, ts, jend);
  if (sI > 0) r_int_im<1>(mem, aI, r, tc, ts, jend);
  else r_int_im<-1>(mem, aI, r, tc, ts, jend);
 }
 if (r >= 2) {
  const int j0= r / 2;
  {
   const int i0= aR + sR * j0, i1= aR + sR * (2 * r - j0), i2= aR + sR * (2 * r + j0), i3= aR + sR * (4 * r - j0);
   const double A= mem[i0], D= mem[i1], E= mem[i2], H= mem[i3];
   mem[i0]= A + D + E + H;
   mem[i1]= SQ2 * (A - D - E + H);
   mem[i2]= -(A - D + E - H);
   mem[i3]= SQ2 * (A + D - E - H);
  }
  {
   const int i0= aI + sI * j0, i1= aI + sI * (2 * r - j0), i2= aI + sI * (2 * r + j0), i3= aI + sI * (4 * r - j0);
   const double A= mem[i0], D= mem[i1], E= mem[i2], H= mem[i3];
   mem[i0]= A - D + E - H;
   mem[i1]= -SQ2 * (A + D - E - H);
   mem[i2]= A + D + E + H;
   mem[i3]= SQ2 * (A - D - E + H);
  }
 }
 {
  const int p0= aR, p2= aR + sR * (2 * r), p1= aR + sR * r, p3= aR + sR * (3 * r);
  const double A= mem[p0], B= mem[p2], C= mem[p1], D= mem[p3];
  mem[p0]= A + B;
  mem[p2]= A - B;
  mem[p1]= C + D;
  mem[p3]= C - D;
 }
 {
  const int p0= aI, p2= aI + sI * (2 * r), p1= aI + sI * r, p3= aI + sI * (3 * r);
  const double A= mem[p0], B= mem[p2], C= mem[p1], D= mem[p3];
  mem[p0]= A + B;
  mem[p2]= A - B;
  mem[p1]= -C + D;
  mem[p3]= C + D;
 }
 dif_U_disp<SR, SI>(mem, n >> 1, aR, aR, aI, T);
 dif_V_disp<SR, SI>(mem, r, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                    aR + 2 * sR * r, T);
 dif_U_disp<SI, SR>(mem, n >> 1, aI + 2 * sI * r, aI, aR + 2 * sR * r, T);
 dif_V_disp<SI, SR>(mem, r, aI + 3 * sI * r, aI + 2 * sI * r, aR + 3 * sR * r, aR + 4 * sR * r, aR + 3 * sR * r,
                    aI + 4 * sI * r, T);
}

// ============================== 逆変換 (dit = dif の随伴) ==============================
template <int SR> [[gnu::always_inline]] inline void u_int_adj_re(double* mem, int aR, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd g0= dld<SR>(mem, aR, j), g1= dld<-SR>(mem, aR + SR * r, j), g2= dld<SR>(mem, aR + SR * r, j),
           g3= dld<-SR>(mem, aR + 2 * SR * r, j);
  vd t1= g2, t2= g3;
  rc4(t1, t2, c, s);
  w4<SR>(mem, aR, r, j, vadd(g0, t1), vadd(g1, t2), vsub(g1, t2), vsub(g0, t1));
 }
 auto one = [&](int j) {
  const double c= tc[j], s= ts[j];
  const int pj= aR + SR * j, prj= aR + SR * (r - j), prj2= aR + SR * (r + j), p2rj= aR + SR * (2 * r - j);
  const double g0= mem[pj], g1= mem[prj], g2= mem[prj2], g3= mem[p2rj];
  double t1= g2, t2= g3;
  rc1(t1, t2, c, s);
  mem[pj]= g0 + t1;
  mem[prj]= g1 + t2;
  mem[prj2]= g1 - t2;
  mem[p2rj]= g0 - t1;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int SI> [[gnu::always_inline]] inline void u_int_adj_im(double* mem, int aI, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), s= vld(ts + j);
  const vd g0= dld<SI>(mem, aI, j), g1= dld<-SI>(mem, aI + SI * r, j), g2= dld<SI>(mem, aI + SI * r, j),
           g3= dld<-SI>(mem, aI + 2 * SI * r, j);
  vd t1= g2, t2= vneg(g3);
  rr4(t1, t2, c, s);
  w4<SI>(mem, aI, r, j, vadd(g0, t1), vadd(g1, t2), vadd(vneg(g1), t2), vadd(vneg(g0), t1));
 }
 auto one = [&](int j) {
  const double c= tc[j], s= ts[j];
  const int qj= aI + SI * j, qrj= aI + SI * (r - j), qrj2= aI + SI * (r + j), q2rj= aI + SI * (2 * r - j);
  const double g0= mem[qj], g1= mem[qrj], g2= mem[qrj2], g3= mem[q2rj];
  double t1= g2, t2= -g3;
  rr1(t1, t2, c, s);
  mem[qj]= g0 + t1;
  mem[qrj]= g1 + t2;
  mem[qrj2]= -g1 + t2;
  mem[q2rj]= -g0 + t1;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int NN, int SR, int SI>
inline void dit_U_t(double* mem, int n_in, int aR, int r0, int aI, const TrigTables& T) {
 const int n= NN ? NN : n_in;
 constexpr int sR= SR, sI= SI;
 if (n == 2) {
  const int p0= r0, p1= aR + sR;
  const double A= mem[p0], B= mem[p1];
  mem[p0]= A + B;
  mem[p1]= A - B;
  return;
 }
 const int r= n >> 2, k= __builtin_ctz(unsigned(n));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 if constexpr (NN != 0) {
  dit_V_t<NN / 4, SR, SI>(mem, 0, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                          aR + 2 * sR * r, T);
  dit_U_t<NN / 2, SR, SI>(mem, 0, aR, r0, aI, T);
 } else {
  dit_V_disp<SR, SI>(mem, r, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                     aR + 2 * sR * r, T);
  dit_U_disp<SR, SI>(mem, n >> 1, aR, r0, aI, T);
 }
 mem[aI + sI * r]= -mem[aI + sI * r];
 {
  const int p0= r0, p2r= aR + sR * (2 * r);
  const double A= mem[p0], D= mem[p2r];
  mem[p0]= A + D;
  mem[p2r]= A - D;
 }
 if (r >= 2) {
  const int j0= r / 2;
  const int pj= aR + sR * j0, p2rj= aR + sR * (2 * r - j0);
  const double A= mem[pj], D= mem[p2rj];
  const int qj= aI + sI * j0, q2rj= aI + sI * (2 * r - j0);
  const double g0= mem[qj], g1= mem[q2rj];
  mem[pj]= A + SQ2 * D;
  mem[p2rj]= A - SQ2 * D;
  mem[qj]= g0 - SQ2 * g1;
  mem[q2rj]= -g0 - SQ2 * g1;
 }
 const int jend= r / 2 - 1;
 if (jend >= 1) {
  if (sR > 0) u_int_adj_re<1>(mem, aR, r, tc, ts, jend);
  else u_int_adj_re<-1>(mem, aR, r, tc, ts, jend);
  if (sI > 0) u_int_adj_im<1>(mem, aI, r, tc, ts, jend);
  else u_int_adj_im<-1>(mem, aI, r, tc, ts, jend);
 }
}

template <int SB, int SC> [[gnu::always_inline]] inline void v_int_adj_re(double* mem, int aBr, int aCr, int s, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd g0= dld<SB>(mem, aBr, j), g1= dld<-SB>(mem, aBr + SB * s, j), g2= dld<SB>(mem, aBr + SB * s, j),
           g3= dld<-SB>(mem, aBr + 2 * SB * s, j);
  const vd h0= dld<SC>(mem, aCr, j), h1= dld<-SC>(mem, aCr + SC * s, j), h2= dld<SC>(mem, aCr + SC * s, j),
           h3= dld<-SC>(mem, aCr + 2 * SC * s, j);
  vd r1= g2, r2= g3, r1b= h2, r2b= h3;
  rc4(r1, r2, c, sn);
  rc4(r1b, r2b, c, sn);
  const vd rsum= vadd(r1, r1b), rdif= vsub(r1, r1b), ssum= vadd(r2, r2b), sdif= vsub(r2, r2b);
  const vd s0= vadd(g0, h0), d0= vsub(g0, h0), s1= vadd(g1, h1), d1= vsub(g1, h1);
  w4<SB>(mem, aBr, s, j, vadd(s0, rsum), vadd(s1, ssum), vsub(s1, ssum), vsub(s0, rsum));
  w4<SC>(mem, aCr, s, j, vadd(d0, rdif), vadd(d1, sdif), vsub(d1, sdif), vsub(d0, rdif));
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int i1= aBr + SB * j, i2= aBr + SB * (s - j), i3= aBr + SB * (s + j), i4= aBr + SB * (2 * s - j);
  const int j1= aCr + SC * j, j2= aCr + SC * (s - j), j3= aCr + SC * (s + j), j4= aCr + SC * (2 * s - j);
  const double g0= mem[i1], g1= mem[i2], g2= mem[i3], g3= mem[i4];
  const double h0= mem[j1], h1= mem[j2], h2= mem[j3], h3= mem[j4];
  double r1= g2, r2= g3, r1b= h2, r2b= h3;
  rc1(r1, r2, c, sn);
  rc1(r1b, r2b, c, sn);
  const double rsum= r1 + r1b, rdif= r1 - r1b, ssum= r2 + r2b, sdif= r2 - r2b;
  const double s0= g0 + h0, d0= g0 - h0, s1= g1 + h1, d1= g1 - h1;
  mem[i1]= s0 + rsum;
  mem[i2]= s1 + ssum;
  mem[i3]= s1 - ssum;
  mem[i4]= s0 - rsum;
  mem[j1]= d0 + rdif;
  mem[j2]= d1 + sdif;
  mem[j3]= d1 - sdif;
  mem[j4]= d0 - rdif;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int SB, int SC> [[gnu::always_inline]] inline void v_int_adj_im(double* mem, int aBi, int aCi, int s, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd g0= dld<SB>(mem, aBi, j), g1= dld<-SB>(mem, aBi + SB * s, j), g2= dld<SB>(mem, aBi + SB * s, j),
           g3= dld<-SB>(mem, aBi + 2 * SB * s, j);
  const vd h0= dld<SC>(mem, aCi, j), h1= dld<-SC>(mem, aCi + SC * s, j), h2= dld<SC>(mem, aCi + SC * s, j),
           h3= dld<-SC>(mem, aCi + 2 * SC * s, j);
  const vd xd= vsub(vmul(c, g2), vmul(sn, g3)), yd= vadd(vmul(sn, g2), vmul(c, g3));
  const vd xdb= vsub(vmul(c, h2), vmul(sn, h3)), ydb= vadd(vmul(sn, h2), vmul(c, h3));
  const vd xsum= vadd(xd, xdb), xdif= vsub(xd, xdb), ysum= vadd(yd, ydb), ydif= vsub(yd, ydb);
  const vd s0= vadd(g0, h0), d0= vsub(g0, h0), s1= vadd(g1, h1), d1= vsub(g1, h1);
  w4<SB>(mem, aBi, s, j, vadd(s0, xsum), vsub(s1, ysum), vneg(vadd(s1, ysum)), vsub(xsum, s0));
  w4<SC>(mem, aCi, s, j, vadd(d0, xdif), vsub(d1, ydif), vneg(vadd(d1, ydif)), vsub(xdif, d0));
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int i1= aBi + SB * j, i2= aBi + SB * (s - j), i3= aBi + SB * (s + j), i4= aBi + SB * (2 * s - j);
  const int j1= aCi + SC * j, j2= aCi + SC * (s - j), j3= aCi + SC * (s + j), j4= aCi + SC * (2 * s - j);
  const double g0= mem[i1], g1= mem[i2], g2= mem[i3], g3= mem[i4];
  const double h0= mem[j1], h1= mem[j2], h2= mem[j3], h3= mem[j4];
  const double xd= c * g2 - sn * g3, yd= sn * g2 + c * g3;
  const double xdb= c * h2 - sn * h3, ydb= sn * h2 + c * h3;
  const double xsum= xd + xdb, xdif= xd - xdb, ysum= yd + ydb, ydif= yd - ydb;
  const double s0= g0 + h0, d0= g0 - h0, s1= g1 + h1, d1= g1 - h1;
  mem[i1]= s0 + xsum;
  mem[i2]= s1 - ysum;
  mem[i3]= -s1 - ysum;
  mem[i4]= -s0 + xsum;
  mem[j1]= d0 + xdif;
  mem[j2]= d1 - ydif;
  mem[j3]= -d1 - ydif;
  mem[j4]= -d0 + xdif;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int NN, int SR, int SI>
inline void dit_V_t(double* mem, int r_in, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T) {
 const int r= NN ? NN : r_in;
 constexpr int sBr= SR, sBi= SI, sCr= -SI, sCi= -SR;
 if (r == 1) {
  const double A= mem[r0B], B= mem[r0C];
  mem[r0B]= A + B;
  mem[r0C]= A - B;
  return;
 }
 if (r == 2) {
  const int p1= aBr + sBr, p2= aCr + sCr;
  const double A= mem[r0B], B1= mem[p1], C0= mem[r0C], C1= mem[p2];
  mem[r0B]= A + B1 + C0 + C1;
  mem[p1]= A - B1 + C0 - C1;
  mem[r0C]= A + B1 - C0 - C1;
  mem[p2]= A - B1 - C0 + C1;
  return;
 }
 const int s= r >> 2, k= __builtin_ctz(unsigned(r));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 if constexpr (NN != 0) {
  dit_V_t<NN / 4, -SI, -SR>(mem, 0, aCr + sCr * s, aCr + 2 * sCr * s, aCi + sCi * s, aCi + 2 * sCi * s,
                            aCi + sCi * s, aCr + 2 * sCr * s, T);
  dit_U_t<NN / 2, -SI, -SR>(mem, 0, aCr, r0C, aCi, T);
  dit_V_t<NN / 4, SR, SI>(mem, 0, aBr + sBr * s, aBr + 2 * sBr * s, aBi + sBi * s, aBi + 2 * sBi * s,
                          aBi + sBi * s, aBr + 2 * sBr * s, T);
  dit_U_t<NN / 2, SR, SI>(mem, 0, aBr, r0B, aBi, T);
 } else {
  dit_V_disp<-SI, -SR>(mem, s, aCr + sCr * s, aCr + 2 * sCr * s, aCi + sCi * s, aCi + 2 * sCi * s, aCi + sCi * s,
                       aCr + 2 * sCr * s, T);
  dit_U_disp<-SI, -SR>(mem, r >> 1, aCr, r0C, aCi, T);
  dit_V_disp<SR, SI>(mem, s, aBr + sBr * s, aBr + 2 * sBr * s, aBi + sBi * s, aBi + 2 * sBi * s, aBi + sBi * s,
                     aBr + 2 * sBr * s, T);
  dit_U_disp<SR, SI>(mem, r >> 1, aBr, r0B, aBi, T);
 }
 {
  const int i1= aBi + sBi * s, j1= aCi + sCi * s;
  const double A= mem[i1], A2= mem[j1];
  mem[i1]= -(A + A2);
  mem[j1]= -(A - A2);
 }
 {
  const int i1= aBr + sBr * s, j1= aCr + sCr * s;
  const double A= mem[i1], A2= mem[j1];
  mem[i1]= A + A2;
  mem[j1]= A - A2;
 }
 {
  const int i1= r0B, i2= aBr + sBr * (2 * s), j1= r0C, j2= aCr + sCr * (2 * s);
  const double A= mem[i1], B= mem[i2], A2= mem[j1], B2= mem[j2];
  mem[i1]= A + B + A2 + B2;
  mem[i2]= A - B + A2 - B2;
  mem[j1]= A + B - A2 - B2;
  mem[j2]= A - B - A2 + B2;
 }
 if (s >= 2) {
  const int j0= s / 2;
  {
   const int i1= aBi + sBi * j0, i4= aBi + sBi * (2 * s - j0);
   const int j1= aCi + sCi * j0, j4= aCi + sCi * (2 * s - j0);
   const double a= mem[i1], b= mem[i4], c1= mem[j1], d= mem[j4];
   mem[i1]= (a + c1) - SQ2 * (b + d);
   mem[i4]= -(a + c1) - SQ2 * (b + d);
   mem[j1]= (a - c1) - SQ2 * (b - d);
   mem[j4]= -(a - c1) - SQ2 * (b - d);
  }
  {
   const int i1= aBr + sBr * j0, i4= aBr + sBr * (2 * s - j0);
   const int j1= aCr + sCr * j0, j4= aCr + sCr * (2 * s - j0);
   const double a= mem[i1], b= mem[i4], c1= mem[j1], d= mem[j4];
   mem[i1]= (a + c1) + SQ2 * (b + d);
   mem[i4]= (a + c1) - SQ2 * (b + d);
   mem[j1]= (a - c1) + SQ2 * (b - d);
   mem[j4]= (a - c1) - SQ2 * (b - d);
  }
 }
 const int jend= s / 2 - 1;
 if (jend >= 1) {
  if (sBi > 0) {
   if (sCi > 0) v_int_adj_im<1, 1>(mem, aBi, aCi, s, tc, ts, jend);
   else v_int_adj_im<1, -1>(mem, aBi, aCi, s, tc, ts, jend);
  } else {
   if (sCi > 0) v_int_adj_im<-1, 1>(mem, aBi, aCi, s, tc, ts, jend);
   else v_int_adj_im<-1, -1>(mem, aBi, aCi, s, tc, ts, jend);
  }
  if (sBr > 0) {
   if (sCr > 0) v_int_adj_re<1, 1>(mem, aBr, aCr, s, tc, ts, jend);
   else v_int_adj_re<1, -1>(mem, aBr, aCr, s, tc, ts, jend);
  } else {
   if (sCr > 0) v_int_adj_re<-1, 1>(mem, aBr, aCr, s, tc, ts, jend);
   else v_int_adj_re<-1, -1>(mem, aBr, aCr, s, tc, ts, jend);
  }
 }
}

template <int S> [[gnu::always_inline]] inline void r_int_adj_re(double* mem, int aR, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd g0= dld<S>(mem, aR, j), g1= dld<-S>(mem, aR + S * r, j), g2= dld<S>(mem, aR + S * r, j),
           g3= dld<-S>(mem, aR + 2 * S * r, j), g4= dld<S>(mem, aR + 2 * S * r, j),
           g5= dld<-S>(mem, aR + 3 * S * r, j), g6= dld<S>(mem, aR + 3 * S * r, j),
           g7= dld<-S>(mem, aR + 4 * S * r, j);
  const vd pd= g0, qd= g1;
  vd ud= g2, vd2= g3;
  rc4(ud, vd2, c, sn);
  const vd wd= vneg(g4), xd= vneg(g5);
  const vd yd= vfnma(c, g6, vmul(sn, g7));
  const vd zd= vfma(sn, g6, vmul(c, g7));
  const vd wdy= vadd(wd, yd), xdz= vadd(xd, zd);
  const vd Bp= vsub(pd, ud), Ap= vadd(pd, ud);
  const vd Dq= vsub(qd, vd2), Cq= vadd(qd, vd2);
  const vd o0= vadd(Ap, wdy);
  const vd o1= vadd(Cq, xdz);
  const vd o2= vsub(Dq, vsub(xd, zd));
  const vd o3= vsub(vadd(Bp, yd), wd);
  const vd o4= vadd(Bp, vsub(wd, yd));
  const vd o5= vadd(Dq, vsub(xd, zd));
  const vd o6= vsub(Cq, xdz);
  const vd o7= vsub(Ap, wdy);
  w8<S>(mem, aR, r, j, o0, o1, o2, o3, o4, o5, o6, o7);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int idx[8]= {aR + S * j, aR + S * (r - j), aR + S * (r + j), aR + S * (2 * r - j),
                     aR + S * (2 * r + j), aR + S * (3 * r - j), aR + S * (3 * r + j), aR + S * (4 * r - j)};
  const double g0= mem[idx[0]], g1= mem[idx[1]], g2= mem[idx[2]], g3= mem[idx[3]];
  const double g4= mem[idx[4]], g5= mem[idx[5]], g6= mem[idx[6]], g7= mem[idx[7]];
  const double pd= g0, qd= g1;
  double ud= g2, vd= g3;
  rc1(ud, vd, c, sn);
  const double wd= -g4, xd= -g5;
  const double yd= -c * g6 + sn * g7, zd= sn * g6 + c * g7;
  mem[idx[0]]= pd + ud + wd + yd;
  mem[idx[1]]= qd + vd + xd + zd;
  mem[idx[2]]= qd - vd - xd + zd;
  mem[idx[3]]= pd - ud - wd + yd;
  mem[idx[4]]= pd - ud + wd - yd;
  mem[idx[5]]= qd - vd + xd - zd;
  mem[idx[6]]= qd + vd - xd - zd;
  mem[idx[7]]= pd + ud - wd - yd;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}
template <int S> [[gnu::always_inline]] inline void r_int_adj_im(double* mem, int aI, int r, const double* tc, const double* ts, int jend) {
 int j= 1;
 for (; j + 3 <= jend; j+= 4) {
  const vd c= vld(tc + j), sn= vld(ts + j);
  const vd g0= dld<S>(mem, aI, j), g1= dld<-S>(mem, aI + S * r, j), g2= dld<S>(mem, aI + S * r, j),
           g3= dld<-S>(mem, aI + 2 * S * r, j), g4= dld<S>(mem, aI + 2 * S * r, j),
           g5= dld<-S>(mem, aI + 3 * S * r, j), g6= dld<S>(mem, aI + 3 * S * r, j),
           g7= dld<-S>(mem, aI + 4 * S * r, j);
  const vd w2= g0, x2= g1;
  const vd yd= vsub(vmul(c, g2), vmul(sn, g3));
  const vd zd= vneg(vfma(sn, g2, vmul(c, g3)));
  const vd p2= g4, q2= g5;
  vd u2= g6, v2= g7;
  rc4(u2, v2, c, sn);
  const vd wp= vadd(w2, p2), wm= vsub(p2, w2);
  const vd xp= vadd(x2, q2), xm= vsub(q2, x2);
  const vd yv= vadd(yd, u2), yu= vsub(yd, u2);
  const vd zv= vadd(zd, v2), zu= vsub(zd, v2);
  const vd o0= vadd(wp, yv);
  const vd o1= vadd(xp, zv);
  const vd o2= vadd(xm, zu);
  const vd o3= vadd(wm, yu);
  const vd o4= vsub(wp, yv);
  const vd o5= vsub(xp, zv);
  const vd o6= vsub(xm, zu);
  const vd o7= vsub(wm, yu);
  w8<S>(mem, aI, r, j, o0, o1, o2, o3, o4, o5, o6, o7);
 }
 auto one = [&](int j) {
  const double c= tc[j], sn= ts[j];
  const int idx[8]= {aI + S * j, aI + S * (r - j), aI + S * (r + j), aI + S * (2 * r - j),
                     aI + S * (2 * r + j), aI + S * (3 * r - j), aI + S * (3 * r + j), aI + S * (4 * r - j)};
  const double g0= mem[idx[0]], g1= mem[idx[1]], g2= mem[idx[2]], g3= mem[idx[3]];
  const double g4= mem[idx[4]], g5= mem[idx[5]], g6= mem[idx[6]], g7= mem[idx[7]];
  const double w2= g0, x2= g1;
  const double yd= c * g2 - sn * g3, zd= -sn * g2 - c * g3;
  const double p2= g4, q2= g5;
  double u2= g6, v2= g7;
  rc1(u2, v2, c, sn);
  mem[idx[0]]= w2 + yd + p2 + u2;
  mem[idx[1]]= x2 + zd + q2 + v2;
  mem[idx[2]]= -x2 + zd + q2 - v2;
  mem[idx[3]]= -w2 + yd + p2 - u2;
  mem[idx[4]]= w2 - yd + p2 - u2;
  mem[idx[5]]= x2 - zd + q2 - v2;
  mem[idx[6]]= -x2 - zd + q2 + v2;
  mem[idx[7]]= -w2 - yd + p2 + u2;
 };
 if (j <= jend) {
  one(j);
  if (j + 1 <= jend) {
   one(j + 1);
   if (j + 2 <= jend) one(j + 2);
  }
 }
}

template <int SR, int SI>
inline void dit_R_t(double* mem, int n, int aR, int aI, const TrigTables& T) {
 constexpr int sR= SR, sI= SI;
 if (n == 2) {
  {
   const int p0= aR, p1= aR + sR;
   const double A= mem[p0], B= mem[p1];
   mem[p0]= A + B;
   mem[p1]= A - B;
  }
  {
   const int p0= aI, p1= aI + sI;
   const double A= mem[p0], B= mem[p1];
   mem[p0]= A + B;
   mem[p1]= A - B;
  }
  return;
 }
 const int r= n >> 2, k= __builtin_ctz(unsigned(n));
 const double* tc= T.tc[k];
 const double* ts= T.ts[k];
 dit_V_disp<SI, SR>(mem, r, aI + 3 * sI * r, aI + 2 * sI * r, aR + 3 * sR * r, aR + 4 * sR * r, aR + 3 * sR * r,
                    aI + 4 * sI * r, T);
 dit_U_disp<SI, SR>(mem, n >> 1, aI + 2 * sI * r, aI, aR + 2 * sR * r, T);
 dit_V_disp<SR, SI>(mem, r, aR + sR * r, aR + 2 * sR * r, aI + sI * r, aI + 2 * sI * r, aI + sI * r,
                    aR + 2 * sR * r, T);
 dit_U_disp<SR, SI>(mem, n >> 1, aR, aR, aI, T);
 {
  const int p1= aI + sI * r, p3= aI + sI * (3 * r);
  const double A= mem[p1], B= mem[p3];
  mem[p1]= -A + B;
  mem[p3]= A + B;
 }
 {
  const int p0= aI, p2= aI + sI * (2 * r);
  const double A= mem[p0], B= mem[p2];
  mem[p0]= A + B;
  mem[p2]= A - B;
 }
 {
  const int p1= aR + sR * r, p3= aR + sR * (3 * r);
  const double A= mem[p1], B= mem[p3];
  mem[p1]= A + B;
  mem[p3]= A - B;
 }
 {
  const int p0= aR, p2= aR + sR * (2 * r);
  const double A= mem[p0], B= mem[p2];
  mem[p0]= A + B;
  mem[p2]= A - B;
 }
 if (r >= 2) {
  const int j0= r / 2;
  {
   const int i0= aI + sI * j0, i1= aI + sI * (2 * r - j0), i2= aI + sI * (2 * r + j0), i3= aI + sI * (4 * r - j0);
   const double g0= mem[i0], g1= mem[i1], g2= mem[i2], g3= mem[i3];
   mem[i0]= g0 - SQ2 * g1 + g2 + SQ2 * g3;
   mem[i1]= -g0 - SQ2 * g1 + g2 - SQ2 * g3;
   mem[i2]= g0 + SQ2 * g1 + g2 - SQ2 * g3;
   mem[i3]= -g0 + SQ2 * g1 + g2 + SQ2 * g3;
  }
  {
   const int i0= aR + sR * j0, i1= aR + sR * (2 * r - j0), i2= aR + sR * (2 * r + j0), i3= aR + sR * (4 * r - j0);
   const double g0= mem[i0], g1= mem[i1], g2= mem[i2], g3= mem[i3];
   mem[i0]= g0 + SQ2 * g1 - g2 + SQ2 * g3;
   mem[i1]= g0 - SQ2 * g1 + g2 + SQ2 * g3;
   mem[i2]= g0 - SQ2 * g1 - g2 - SQ2 * g3;
   mem[i3]= g0 + SQ2 * g1 + g2 - SQ2 * g3;
  }
 }
 const int jend= r / 2 - 1;
 if (jend >= 1) {
  if (sI > 0) r_int_adj_im<1>(mem, aI, r, tc, ts, jend);
  else r_int_adj_im<-1>(mem, aI, r, tc, ts, jend);
  if (sR > 0) r_int_adj_re<1>(mem, aR, r, tc, ts, jend);
  else r_int_adj_re<-1>(mem, aR, r, tc, ts, jend);
 }
}

// 葉の上限 (U は n <= 16、V は r <= 16 を展開する)。
template <int SR, int SI> inline void dif_U_disp(double* mem, int n, int aR, int r0, int aI, const TrigTables& T) {
 switch (n) {
  case 2: dif_U_t<2, SR, SI>(mem, 2, aR, r0, aI, T); return;
  case 4: dif_U_t<4, SR, SI>(mem, 4, aR, r0, aI, T); return;
  case 8: dif_U_t<8, SR, SI>(mem, 8, aR, r0, aI, T); return;
  case 16: dif_U_t<16, SR, SI>(mem, 16, aR, r0, aI, T); return;
  default: dif_U_t<0, SR, SI>(mem, n, aR, r0, aI, T); return;
 }
}
template <int SR, int SI>
inline void dif_V_disp(double* mem, int r, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T) {
 switch (r) {
  case 1: dif_V_t<1, SR, SI>(mem, 1, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 2: dif_V_t<2, SR, SI>(mem, 2, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 4: dif_V_t<4, SR, SI>(mem, 4, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 8: dif_V_t<8, SR, SI>(mem, 8, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 16: dif_V_t<16, SR, SI>(mem, 16, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  default: dif_V_t<0, SR, SI>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
 }
}
template <int SR, int SI> inline void dit_U_disp(double* mem, int n, int aR, int r0, int aI, const TrigTables& T) {
 switch (n) {
  case 2: dit_U_t<2, SR, SI>(mem, 2, aR, r0, aI, T); return;
  case 4: dit_U_t<4, SR, SI>(mem, 4, aR, r0, aI, T); return;
  case 8: dit_U_t<8, SR, SI>(mem, 8, aR, r0, aI, T); return;
  case 16: dit_U_t<16, SR, SI>(mem, 16, aR, r0, aI, T); return;
  default: dit_U_t<0, SR, SI>(mem, n, aR, r0, aI, T); return;
 }
}
template <int SR, int SI>
inline void dit_V_disp(double* mem, int r, int aBr, int r0B, int aBi, int aCr, int r0C, int aCi, const TrigTables& T) {
 switch (r) {
  case 1: dit_V_t<1, SR, SI>(mem, 1, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 2: dit_V_t<2, SR, SI>(mem, 2, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 4: dit_V_t<4, SR, SI>(mem, 4, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 8: dit_V_t<8, SR, SI>(mem, 8, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  case 16: dit_V_t<16, SR, SI>(mem, 16, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
  default: dit_V_t<0, SR, SI>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T); return;
 }
}
void dif_U(double* mem, int n, int aR, int sR, int r0, int aI, int sI, const TrigTables& T) {
 if (sR > 0) {
  if (sI > 0) dif_U_disp<1, 1>(mem, n, aR, r0, aI, T);
  else dif_U_disp<1, -1>(mem, n, aR, r0, aI, T);
 } else {
  if (sI > 0) dif_U_disp<-1, 1>(mem, n, aR, r0, aI, T);
  else dif_U_disp<-1, -1>(mem, n, aR, r0, aI, T);
 }
}
void dif_V(double* mem, int r, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi,
           const TrigTables& T) {
 (void)sCr, (void)sCi;
 if (sBr > 0) {
  if (sBi > 0) dif_V_disp<1, 1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
  else dif_V_disp<1, -1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
 } else {
  if (sBi > 0) dif_V_disp<-1, 1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
  else dif_V_disp<-1, -1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
 }
}
void dif_R(double* mem, int n, int aR, int sR, int aI, int sI, const TrigTables& T) {
 if (sR > 0) {
  if (sI > 0) dif_R_t<1, 1>(mem, n, aR, aI, T);
  else dif_R_t<1, -1>(mem, n, aR, aI, T);
 } else {
  if (sI > 0) dif_R_t<-1, 1>(mem, n, aR, aI, T);
  else dif_R_t<-1, -1>(mem, n, aR, aI, T);
 }
}
void dit_U(double* mem, int n, int aR, int sR, int r0, int aI, int sI, const TrigTables& T) {
 if (sR > 0) {
  if (sI > 0) dit_U_disp<1, 1>(mem, n, aR, r0, aI, T);
  else dit_U_disp<1, -1>(mem, n, aR, r0, aI, T);
 } else {
  if (sI > 0) dit_U_disp<-1, 1>(mem, n, aR, r0, aI, T);
  else dit_U_disp<-1, -1>(mem, n, aR, r0, aI, T);
 }
}
void dit_V(double* mem, int r, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi,
           const TrigTables& T) {
 (void)sCr, (void)sCi;
 if (sBr > 0) {
  if (sBi > 0) dit_V_disp<1, 1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
  else dit_V_disp<1, -1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
 } else {
  if (sBi > 0) dit_V_disp<-1, 1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
  else dit_V_disp<-1, -1>(mem, r, aBr, r0B, aBi, aCr, r0C, aCi, T);
 }
}
void dit_R(double* mem, int n, int aR, int sR, int aI, int sI, const TrigTables& T) {
 if (sR > 0) {
  if (sI > 0) dit_R_t<1, 1>(mem, n, aR, aI, T);
  else dit_R_t<1, -1>(mem, n, aR, aI, T);
 } else {
  if (sI > 0) dit_R_t<-1, 1>(mem, n, aR, aI, T);
  else dit_R_t<-1, -1>(mem, n, aR, aI, T);
 }
}

// ============================== DIF 出力スロットと周波数の対応 ==============================
// DIF の出力のスロット s のラベル (t, ch) を再帰で追う。
// ch = 0 のスロットが Re DFT_+ の t 番目、ch = 1 のスロットが Im DFT_+ の t 番目になる (DFT_+ は exp(+2πi kt/n))。
// 葉 (U は nn <= 16、V は r <= 16) はテンプレートで展開する。
// put は sr/si (周波数 -> スロット) と、スロット順に引く表 invtab/invtabz (untangle の逆で使う) を書く。
// invtab の符号化: k | qA<<21 | qB<<23 | plus<<25 | endpoint<<26 (G = [G0 | G1]、オフセットは q*h + k)。
// untangle_inv_zero の式 (G1 = 0) も、同じ表から ch = (qA != 0)、plus、endpoint を読んで作る。
struct LabelBuilder {
 int n, h;
 int* sr;
 int* si;
 u32* invtab;
 [[gnu::always_inline]] inline void put(int slot, int t, int ch) {
  int tv= t;
  if (tv < 0) tv+= n;
  if (tv < 0) tv+= n;
  if (tv >= n) tv-= n;
  if (tv >= n) tv-= n;
  const u32 tvv= u32(tv);
  if (ch == 0) sr[tv]= slot;
  else si[tv]= slot;
  const u32 k= tvv < u32(n - tv) ? tvv : u32(n - tv);
  const bool endp= (tvv == 0) || (tvv == u32(h));
  const bool hi= tvv > u32(h);
  u32 qA, qB, plus;
  if (ch == 0) {
   qA= 0;
   qB= 3;
   plus= hi ? 1u : 0u;
  } else {
   const bool t0= (tvv == 0) || (tvv >= u32(h));
   qA= t0 ? 2u : 1u;
   qB= t0 ? 1u : 2u;
   plus= t0 ? 0u : 1u;
  }
  invtab[slot]= k | (qA << 21) | (qB << 23) | (plus << 25) | ((endp ? 1u : 0u) << 26);
 }
 template <int NN>
 inline void tU_t(int nn_in, int aR, int sR, int r0, int aI, int sI, int base, int step, int ch) {
  const int nn= NN ? NN : nn_in;
  if (nn == 2) {
   put(r0, base, ch);
   put(aR + sR, base + step, ch);
   return;
  }
  const int r= nn >> 2;
  if constexpr (NN != 0) {
   tU_t<NN / 2>(0, aR, sR, r0, aI, sI, base, 2 * step, ch);
   tV_t<NN / 4>(0, aR + sR * r, sR, aR + 2 * sR * r, aI + sI * r, sI, aI + 2 * sI * r, -sI, aI + sI * r,
                aR + 2 * sR * r, -sR, base + step, 4 * step, base - step, 4 * step, ch);
  } else {
   tU(nn >> 1, aR, sR, r0, aI, sI, base, 2 * step, ch);
   tV(r, aR + sR * r, sR, aR + 2 * sR * r, aI + sI * r, sI, aI + 2 * sI * r, -sI, aI + sI * r, aR + 2 * sR * r, -sR,
      base + step, 4 * step, base - step, 4 * step, ch);
  }
 }
 template <int NN>
 inline void tV_t(int r_in, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi,
                  int bp, int sp, int bq, int sq, int ch) {
  const int r= NN ? NN : r_in;
  if (r == 1) {
   put(r0B, bp, ch);
   put(r0C, bq, ch);
   return;
  }
  if (r == 2) {
   put(r0B, bp, ch);
   put(aBr + sBr, bp + sp, ch);
   put(r0C, bq, ch);
   put(aCr + sCr, bq + sq, ch);
   return;
  }
  const int s= r >> 2;
  if constexpr (NN != 0) {
   tU_t<NN / 2>(0, aBr, sBr, r0B, aBi, sBi, bp, 2 * sp, ch);
   tV_t<NN / 4>(0, aBr + sBr * s, sBr, aBr + 2 * sBr * s, aBi + sBi * s, sBi, aBi + 2 * sBi * s, -sBi,
                aBi + sBi * s, aBr + 2 * sBr * s, -sBr, bp + sp, 4 * sp, bp - sp, 4 * sp, ch);
   tU_t<NN / 2>(0, aCr, sCr, r0C, aCi, sCi, bq, 2 * sq, ch);
   tV_t<NN / 4>(0, aCr + sCr * s, sCr, aCr + 2 * sCr * s, aCi + sCi * s, sCi, aCi + 2 * sCi * s, -sCi,
                aCi + sCi * s, aCr + 2 * sCr * s, -sCr, bq + sq, 4 * sq, bq - sq, 4 * sq, ch);
  } else {
   tU(r >> 1, aBr, sBr, r0B, aBi, sBi, bp, 2 * sp, ch);
   tV(s, aBr + sBr * s, sBr, aBr + 2 * sBr * s, aBi + sBi * s, sBi, aBi + 2 * sBi * s, -sBi, aBi + sBi * s,
      aBr + 2 * sBr * s, -sBr, bp + sp, 4 * sp, bp - sp, 4 * sp, ch);
   tU(r >> 1, aCr, sCr, r0C, aCi, sCi, bq, 2 * sq, ch);
   tV(s, aCr + sCr * s, sCr, aCr + 2 * sCr * s, aCi + sCi * s, sCi, aCi + 2 * sCi * s, -sCi, aCi + sCi * s,
      aCr + 2 * sCr * s, -sCr, bq + sq, 4 * sq, bq - sq, 4 * sq, ch);
  }
 }
 inline void tU(int nn, int aR, int sR, int r0, int aI, int sI, int base, int step, int ch) {
  switch (nn) {
   case 2: tU_t<2>(0, aR, sR, r0, aI, sI, base, step, ch); return;
   case 4: tU_t<4>(0, aR, sR, r0, aI, sI, base, step, ch); return;
   case 8: tU_t<8>(0, aR, sR, r0, aI, sI, base, step, ch); return;
   case 16: tU_t<16>(0, aR, sR, r0, aI, sI, base, step, ch); return;
   default: tU_t<0>(nn, aR, sR, r0, aI, sI, base, step, ch); return;
  }
 }
 inline void tV(int r, int aBr, int sBr, int r0B, int aBi, int sBi, int aCr, int sCr, int r0C, int aCi, int sCi, int bp,
                int sp, int bq, int sq, int ch) {
  switch (r) {
   case 1: tV_t<1>(0, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
   case 2: tV_t<2>(0, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
   case 4: tV_t<4>(0, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
   case 8: tV_t<8>(0, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
   case 16: tV_t<16>(0, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
   default: tV_t<0>(r, aBr, sBr, r0B, aBi, sBi, aCr, sCr, r0C, aCi, sCi, bp, sp, bq, sq, ch); return;
  }
 }
 void tR(int nn, int aR, int sR, int aI, int sI, int bar, int sar, int bai, int sai) {
  if (nn == 2) {
   put(aR, bar, 0);
   put(aR + sR, bar + sar, 0);
   put(aI, bai, 1);
   put(aI + sI, bai + sai, 1);
   return;
  }
  const int r= nn >> 2;
  tU(nn >> 1, aR, sR, aR, aI, sI, bar, 2 * sar, 0);
  tV(r, aR + sR * r, sR, aR + 2 * sR * r, aI + sI * r, sI, aI + 2 * sI * r, -sI, aI + sI * r, aR + 2 * sR * r, -sR,
     bar + sar, 4 * sar, bar - sar, 4 * sar, 0);
  tU(nn >> 1, aI + 2 * sI * r, sI, aI, aR + 2 * sR * r, sR, bai, 2 * sai, 1);
  tV(r, aI + 3 * sI * r, sI, aI + 2 * sI * r, aR + 3 * sR * r, sR, aR + 4 * sR * r, -sR, aR + 3 * sR * r,
     aI + 4 * sI * r, -sI, bai + sai, 4 * sai, bai - sai, 4 * sai, 1);
 }
};

struct Pairing {
 using IArr= alloc_internal::RawRegion<int, false, false, std::size_t(1) << 20>;
 using UArr= alloc_internal::RawRegion<u32, false, false, std::size_t(1) << 20>;
 int bits= 0, n= 0, h= 0;
 IArr sr, si;
 UArr invtab;
 void build(int b) {
  bits= b;
  n= 1 << b;
  h= n >> 1;
  sr.allocate(n);
  si.allocate(n);
  invtab.allocate((size_t)2 * n);
  LabelBuilder lb{n, h, sr.get(), si.get(), invtab.get()};
  lb.tR(n, 0, 1, n, 1, 0, 1, 0, 1);
 }
};
inline const Pairing& get_pairing(int bits) {
 static std::vector<Pairing*> cache(MAX_BITS + 1, nullptr);
 if (!cache[bits]) {
  Pairing* p= new Pairing();
  p->build(bits);
  cache[bits]= p;
 }
 return *cache[bits];
}

// DIF の出力 C (2n スロット) から compact な半分のスペクトル 2 本 (S0, S1 を S[0..n), S[n..2n) に) を取り出す。
// compact の並び: re[k] を k (0 <= k <= h)、im[k] を h + k (1 <= k <= h-1) に置く。
void untangle_two(const double* C, const Pairing& P, double* S) {
 const int n= P.n, h= P.h;
 const int* sr= P.sr.get();
 const int* si= P.si.get();
 S[0]= C[sr[0]];
 S[h]= C[sr[h]];
 S[n]= C[si[0]];
 S[n + h]= C[si[h]];
 for (int k= 1; k < h; ++k) {
  const int rk= n - k;
  const double a= C[sr[k]], b= C[si[k]], c= C[sr[rk]], d= C[si[rk]];
  S[k]= 0.5 * (a + c);
  S[h + k]= 0.5 * (b - d);
  S[n + k]= 0.5 * (b + d);
  S[n + h + k]= 0.5 * (c - a);
 }
}
// compact な 2 本 (G0, G1) から DIF の出力スロット C (2n) へ戻す (untangle の逆)。
// G1 が G0 の直後にあるときは、書き先をスロット順に回して連続に書く (invtab を引く)。
void untangle_inv(const double* G0, const double* G1, const Pairing& P, double* C) {
 const int n= P.n;
 if (G1 == G0 + n) {
  const int h= P.h;
  const u32* tab= P.invtab.get();
  for (int s= 0; s < 2 * n; ++s) {
   const u32 c= tab[s];
   const u32 k= c & 0x1FFFFFu;
   const double A= G0[((c >> 21) & 3u) * u32(h) + k];
   const double B= G0[((c >> 23) & 3u) * u32(h) + k];
   C[s]= (c & (1u << 26)) ? A : ((c & (1u << 25)) ? (A + B) : (A - B));
  }
  return;
 }
 const int h= P.h;
 const int* sr= P.sr.get();
 const int* si= P.si.get();
 C[sr[0]]= G0[0];
 C[si[0]]= G1[0];
 C[sr[h]]= G0[h];
 C[si[h]]= G1[h];
 for (int k= 1; k < h; ++k) {
  const int rk= n - k;
  const double g0r= G0[k], g0i= G0[h + k], g1r= G1[k], g1i= G1[h + k];
  C[sr[k]]= g0r - g1i;
  C[sr[rk]]= g0r + g1i;
  C[si[k]]= g0i + g1r;
  C[si[rk]]= g1r - g0i;
 }
}
// G1 = 0 のときの untangle_inv。書き先をスロット順に回す (invtab を引く)。
void untangle_inv_zero(const double* G0, const Pairing& P, double* C) {
 const int n= P.n, h= P.h;
 const u32* tab= P.invtab.get();
 for (int s= 0; s < 2 * n; ++s) {
  const u32 c= tab[s];
  const u32 k= c & 0x1FFFFFu;
  const bool ch1= ((c >> 21) & 3u) != 0;
  const bool plus= (c >> 25) & 1u;
  const bool ep= (c >> 26) & 1u;
  const u32 idx= ch1 ? (ep ? 0u : u32(h) + k) : k;
  const double v= G0[idx];
  const bool neg= ch1 && !plus && !ep;
  C[s]= (ch1 && ep) ? 0.0 : (neg ? -v : v);
 }
}

#ifdef NEO_FFT_MEASURE
inline double measure_max_err= 0.0;
#endif
[[gnu::always_inline]] inline void measure_digit(double v) {
#ifdef NEO_FFT_MEASURE
 const double d= std::fabs(v - std::nearbyint(v));
 if (d > measure_max_err) measure_max_err= d;
#else
 (void)v;
#endif
}

template <class K> void single_mod(const K* a, int n, const K* b, int m, int lo, int hi, K* out, int R, bool same) {
 using Z= K;
 const u32 M= Z::mod();
 if (M == 1) {
  for (int k= lo; k < hi; ++k) out[k - lo]= K();
  return;
 }
 static_assert(std::is_standard_layout_v<K> && sizeof(K) == 4);
 const int bits= __builtin_ctz(unsigned(R));
 const int h= R >> 1;
 TrigTables ts;
 ts.build(bits);
 const Pairing& P= get_pairing(bits);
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
 const double invR= 1.0 / double(R);
 const double inv_split= 1.0 / double(split);
 constexpr double PMAGIC= 6755399441055744.0;  // 1.5 * 2^52 (この桁の足し引きで最近接の整数に丸める)
 Vec pool((size_t)6 * R);
 double* Sa= pool.data();
 double* Sb= pool.data() + 2 * (size_t)R;
 double* X= pool.data() + 4 * (size_t)R;
 // 入力 1 本をひねって符号つきの桁 (lo, hi) に分け、複素 1 本として dif_R し、untangle で 2 本の compact へ。
 const u32 r2= u32(u64(r) * r % M), r4= u32(u64(r2) * r2 % M);
 auto split_one= [&](u32 v, double& lo, double& hi) {
  const i64 sv= v >= half ? i64(v) - i64(M) : i64(v);
  const double q= (double(sv) * inv_split + PMAGIC) - PMAGIC;
  lo= double(sv) - q * double(split);
  hi= q;
 };
 auto pack_pair= [&](const K* src, int len, double* dlo, double* dhi) {
  u32 c0= r, c1= u32(u64(c0) * r % M), c2= u32(u64(c1) * r % M), c3= u32(u64(c2) * r % M);
  int i= 0;
  for (; i + 4 <= len; i+= 4) {
   const u32 v0= u32(u64(src[i].val()) * c0 % M), v1= u32(u64(src[i + 1].val()) * c1 % M);
   const u32 v2= u32(u64(src[i + 2].val()) * c2 % M), v3= u32(u64(src[i + 3].val()) * c3 % M);
   c0= u32(u64(c0) * r4 % M), c1= u32(u64(c1) * r4 % M);
   c2= u32(u64(c2) * r4 % M), c3= u32(u64(c3) * r4 % M);
   split_one(v0, dlo[i], dhi[i]);
   split_one(v1, dlo[i + 1], dhi[i + 1]);
   split_one(v2, dlo[i + 2], dhi[i + 2]);
   split_one(v3, dlo[i + 3], dhi[i + 3]);
  }
  for (; i < len; ++i) {
   const u32 v= u32(u64(src[i].val()) * c0 % M);
   c0= u32(u64(c0) * r % M);
   split_one(v, dlo[i], dhi[i]);
  }
  for (; i < R; ++i) dlo[i]= 0.0, dhi[i]= 0.0;
 };
 auto forward_pair= [&](const K* src, int len, double* dst) {
  pack_pair(src, len, X, X + R);
  dif_R(X, R, 0, 1, R, 1, ts);
  untangle_two(X, P, dst);
 };
 forward_pair(a, n, Sa);
 if (!same) forward_pair(b, m, Sb);
 // 点ごとの積 (compact の並びのまま) を取り、Pll -> X[0..R), Pcr -> X[R..2R), Phh -> Sa[0..R) に置く。
 auto prod_one= [&](int k) {
  const int ki= (k == 0 || k == h) ? -1 : h + k;
  const double a0r= Sa[k], a1r= Sa[R + k];
  const double b0r= same ? a0r : Sb[k], b1r= same ? a1r : Sb[R + k];
  double a0i= 0.0, a1i= 0.0, b0i= 0.0, b1i= 0.0;
  if (ki >= 0) {
   a0i= Sa[ki], a1i= Sa[R + ki];
   b0i= same ? a0i : Sb[ki], b1i= same ? a1i : Sb[R + ki];
  }
  double pr, pi, cr, ci, hr, hi;
  if (same) {
   pr= a0r * a0r - a0i * a0i;
   pi= 2.0 * a0r * a0i;
   cr= 2.0 * (a0r * a1r - a0i * a1i);
   ci= 2.0 * (a0r * a1i + a0i * a1r);
   hr= a1r * a1r - a1i * a1i;
   hi= 2.0 * a1r * a1i;
  } else {
   pr= a0r * b0r - a0i * b0i;
   pi= a0r * b0i + a0i * b0r;
   cr= (a0r * b1r - a0i * b1i) + (a1r * b0r - a1i * b0i);
   ci= (a0r * b1i + a0i * b1r) + (a1r * b0i + a1i * b0r);
   hr= a1r * b1r - a1i * b1i;
   hi= a1r * b1i + a1i * b1r;
  }
  X[k]= pr;
  Sa[k]= hr;
  X[R + k]= cr;
  if (ki >= 0) {
   X[ki]= pi;
   Sa[ki]= hi;
   X[R + ki]= ci;
  }
 };
 prod_one(0);
 prod_one(h);
 {
  const int kend= h - 1;
  int k= 1;
  if (same) {
   for (; k + 4 <= kend; k+= 4) {
    const vd ar= vld(Sa + k), ai= vld(Sa + h + k), hr= vld(Sa + R + k), hi= vld(Sa + R + h + k);
    const vd pr= vsub(vmul(ar, ar), vmul(ai, ai));
    const vd pi= vmul(vadd(ar, ar), ai);
    const vd two= _mm256_set1_pd(2.0);
    const vd crv= vmul(two, vsub(vmul(ar, hr), vmul(ai, hi)));
    const vd civ= vmul(two, vadd(vmul(ar, hi), vmul(ai, hr)));
    const vd hrv= vsub(vmul(hr, hr), vmul(hi, hi));
    const vd hiv= vmul(two, vmul(hr, hi));
    vst(X + k, pr); vst(X + h + k, pi); vst(X + R + k, crv); vst(X + R + h + k, civ);
    vst(Sa + k, hrv); vst(Sa + h + k, hiv);
   }
  } else {
   for (; k + 4 <= kend; k+= 4) {
    const vd ar= vld(Sa + k), ai= vld(Sa + h + k), hr= vld(Sa + R + k), hi= vld(Sa + R + h + k);
    const vd br= vld(Sb + k), bi= vld(Sb + h + k), dr= vld(Sb + R + k), di= vld(Sb + R + h + k);
    const vd pr= vsub(vmul(ar, br), vmul(ai, bi));
    const vd pi= vadd(vmul(ar, bi), vmul(ai, br));
    const vd crv= vadd(vsub(vmul(ar, dr), vmul(ai, di)), vsub(vmul(hr, br), vmul(hi, bi)));
    const vd civ= vadd(vadd(vmul(ar, di), vmul(ai, dr)), vadd(vmul(hr, bi), vmul(hi, br)));
    const vd hrv= vsub(vmul(hr, dr), vmul(hi, di));
    const vd hiv= vadd(vmul(hr, di), vmul(hi, dr));
    vst(X + k, pr); vst(X + h + k, pi); vst(X + R + k, crv); vst(X + R + h + k, civ);
    vst(Sa + k, hrv); vst(Sa + h + k, hiv);
   }
  }
  for (; k <= kend; ++k) prod_one(k);
 }
 // 逆変換 1: (Pll, Pcr) -> xlo, xcross。
 // 逆変換 2: (Phh, 0) -> xhi。
 untangle_inv(X, X + R, P, Sb);
 dit_R(Sb, R, 0, 1, R, 1, ts);
 const u32 c64= u32((u128(1) << 64) % M);
 // 逆向きの 1 本目の結果は i128 (A0 + split*A1) を lo/hi の 2 語に分けて Sb に書き戻す (Sb はもう使わない)。
 for (int k= lo; k < hi; ++k) {
  measure_digit(Sb[k] * invR);
  measure_digit(Sb[R + k] * invR);
  const i64 A0= llround(Sb[k] * invR);
  const i64 A1= llround(Sb[R + k] * invR);
  const i128 T= i128(A0) + i128(A1) * i64(split);
  const u64 lo64= u64(T);
  const i64 hi64= i64(T >> 64);
  std::memcpy(Sb + k, &lo64, 8);
  std::memcpy(Sb + R + k, &hi64, 8);
 }
 untangle_inv_zero(Sa, P, X);
 dit_R(X, R, 0, 1, R, 1, ts);
 const u32 ir2= u32(u64(ir) * ir % M);
 const u32 ir4= u32(u64(ir2) * ir2 % M);
 auto mpow= [&](u32 base, int e) {
  u64 t= 1, b= base;
  for (; e; e>>= 1, b= b * b % M)
   if (e & 1) t= t * b % M;
  return u32(t);
 };
 u32 c0= mpow(ir, lo + 2);
 u32 c1= u32(u64(c0) * ir % M), c2= u32(u64(c1) * ir % M), c3= u32(u64(c2) * ir % M);
 auto acc= [&](int kk, u32 cur) {
  measure_digit(X[kk] * invR);
  const i64 A2= llround(X[kk] * invR);
  u64 lo64, hi64;
  std::memcpy(&lo64, Sb + kk, 8);
  std::memcpy(&hi64, Sb + R + kk, 8);
  const i128 T= (i128(i64(hi64)) << 64) + i128(lo64) + i128(A2) * i64(splitspl);
  out[kk - lo]= (Z(u64(T)) + Z(i64(T >> 64)) * Z::raw(c64)) * Z::raw(cur);
 };
 int k= lo;
 for (; k + 4 <= hi; k+= 4) {
  acc(k, c0), acc(k + 1, c1), acc(k + 2, c2), acc(k + 3, c3);
  c0= u32(u64(c0) * ir4 % M), c1= u32(u64(c1) * ir4 % M);
  c2= u32(u64(c2) * ir4 % M), c3= u32(u64(c3) * ir4 % M);
 }
 for (int t= 0; k < hi; ++k, ++t) {
  const u32 cur= t == 0 ? c0 : t == 1 ? c1 : c2;
  acc(k, cur);
 }
}

template <class K> void convolve_dispatch(const K* a, int n, const K* b, int m, int lo, int hi, K* out);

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
 std::vector<K> sa((std::size_t)ns), sb((std::size_t)ms);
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

template <int ND, int WB>
void single_u64(const u64* a, int n, const u64* b, int m, int lo, int hi, u64* out, int R, bool same) {
 static_assert(ND * WB >= 64);
 const int bits= __builtin_ctz(unsigned(R));
 const int h= R >> 1;
 constexpr u64 LOWMASK= (u64(1) << WB) - 1;
 constexpr u64 NEGB= u64(1) << WB;
 constexpr u64 SIGNB= u64(1) << (WB - 1);
 splitmix64_internal::SplitMix64 rng(0x13198a2e03707344ull);
 const u64 r= rng.next() | 1ull;
 const u64 ir= inv64_internal::inv64(r);
 TrigTables ts;
 ts.build(bits);
 const Pairing& P= get_pairing(bits);
 const int nseq= same ? ND : 2 * ND;
 const int rows= (nseq + 1) & ~1;
 Vec spec((size_t)rows * R);
 Vec X(2 * (size_t)R);
 const double invR= 1.0 / double(R);
 auto pack_row= [&](const u64* src, int len, int dig, double* row) {
  u64 cur= r;
  for (int i= 0; i < R; ++i) {
   u64 v= i < len ? src[i] * cur : 0;
   for (int z= 0; z < dig; ++z) {
    const u64 low= v & LOWMASK;
    const i64 dz= low >= SIGNB ? i64(low) - i64(NEGB) : i64(low);
    v= (v >> WB) + u64(dz < 0);
   }
   const u64 low= v & LOWMASK;
   const i64 dz= low >= SIGNB ? i64(low) - i64(NEGB) : i64(low);
   row[i]= double(dz);
   cur*= r;
  }
 };
 // 前方: 2 本ずつ (余りは 0 と組む)
 for (int p= 0; p < nseq; p+= 2) {
  for (int q= 0; q < 2; ++q) {
   const int z= p + q;
   double* row= X.data() + (size_t)q * R;
   if (z >= nseq) {
    std::fill(row, row + R, 0.0);
   } else if (z < ND) {
    pack_row(a, n, z, row);
   } else {
    pack_row(b, m, z - ND, row);
   }
  }
  dif_R(X.data(), R, 0, 1, R, 1, ts);
  untangle_two(X.data(), P, spec.data() + (size_t)p * R);
 }
 // 積 C_z = sum_{i+j=z} S_i S_j (z = ND-1 から順に、行 z に上書き)
 for (int z= ND - 1; z >= 0; --z) {
  double* outrow= spec.data() + (size_t)z * R;
  for (int k= 0; k <= h; ++k) {
   const int ki= (k == 0 || k == h) ? -1 : h + k;
   double sr0= 0.0, si0= 0.0;
   for (int i= 0; i <= z; ++i) {
    const int j= z - i;
    const double* Arow= spec.data() + (size_t)i * R;
    const double* Brow= same ? spec.data() + (size_t)j * R : spec.data() + (size_t)(ND + j) * R;
    const double ar= Arow[k], br= Brow[k];
    if (ki >= 0) {
     const double ai= Arow[ki], bi= Brow[ki];
     sr0+= ar * br - ai * bi;
     si0+= ar * bi + ai * br;
    } else {
     sr0+= ar * br;
    }
   }
   outrow[k]= sr0;
   if (ki >= 0) outrow[ki]= si0;
  }
 }
 // 逆変換: (C0,C1), (C2,C3), ... の組ごとに dit_R
 for (int z= 0; z < ND; z+= 2) {
  double* Xr= X.data();
  if (z + 1 < ND) {
   untangle_inv(spec.data() + (size_t)z * R, spec.data() + (size_t)(z + 1) * R, P, Xr);
  } else {
   untangle_inv_zero(spec.data() + (size_t)z * R, P, Xr);
  }
  dit_R(Xr, R, 0, 1, R, 1, ts);
  const int nz= (z + 1 < ND) ? 2 : 1;
  for (int k= lo; k < hi; ++k) {
   for (int t= 0; t < nz; ++t) {
    const double v= Xr[(size_t)t * R + k] * invR;
    measure_digit(v);
    out[k - lo]+= u64(i64(llround(v))) << (WB * (z + t));
   }
  }
 }
 u64 cur= ir * ir;
 for (int k= 0; k < hi; ++k) {
  if (k >= lo) out[k - lo]*= cur;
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
  for (int k= lo; k < hi; ++k) out[k - lo]= 0;
  if (R <= U64_SINGLE) single_u64<4, 16>(a, n, b, m, lo, hi, out, R, same);
  else single_u64<5, 13>(a, n, b, m, lo, hi, out, R, same);
 }
}
}  // namespace reflect_dif_internal

struct Fft {
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  reflect_dif_internal::convolve_dispatch<K>(a, n, b, m, lo, hi, out);
 }
};

#if defined(NEO_REFLECT_DIF_GCC_OPTS)
#pragma GCC pop_options
#endif
