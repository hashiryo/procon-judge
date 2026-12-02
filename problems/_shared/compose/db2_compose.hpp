#pragma once
// 合成 f(g) mod x^n。Kinoshita–Li の転置の power projection。g の定数項は 0 であること。
// 実験版 2: db_compose.hpp の build (段を変換の値のまま進める) はそのままに、転置の段を
// 写し (yosupo_409535) の形に書き直したもの。核が変換の口 (dft、idft、even_dft) を持たない
// ときは、db_compose.hpp と同じ範囲の積 (convolve_range) の道に落ちる。
//
// 並び: 段 t の配列 A は長さ Lc = 4m (m = 2^T >= n、T = 段数)。index = y * S_t + x、
// S_t = 2^{T-t+1}、x は (n-1)>>t 次まで、y は 2^t 行まで (行 0 は 1、上端の行は index 2m)。
// build は Q_t を変換のまま倍々に進め、各段の変換 dft(Q_t, Lc) を貯める (qhat[t])。
//
// 転置の段: 答え P_t (x が (n-1)>>t 次まで、y が 2^t 行) を Q_t の逆向きの積で作る。
// 段 t の移りは、2 変数の式 (写しのコメントの式と同じ形)
//   P_t[a][b] = sum_{c,e} P_{t+1}[(a+c-bt)/2][b+e] * (-1)^c * Q_t[c][e]   (a+c = bt mod 2)
// で、bt = ((n-1)>>t) & 1。これは 1 本の配列では
//   P_t(z) = z^bt * P_{t+1}(z^2) * Q_t(-z^{-1})   (mod z^{Lc} - 1)
// になる (Q_t(-z^{-1}) の係数は、Q_t の係数を z の指数の符号を反転して (-1)^c を掛けたもの)。
// 変換の上では、P_{t+1}(z^2) の変換は長さ 2m の順変換の値の対を 4m の位置に配れば作れ、
// Q_t(-z^{-1}) の変換は、評価点 p を -p^{-1} に移す位置の置換 (perm、一度作って使い回す) で
// qhat[t] を引けばよい。よって 1 段は
//   dft(2m) -> 位置の配りと点ごとの積 -> idft(4m) -> 段の窓を取り出す
// の 2 本の変換で済む (今の形は段ごとに長さ 4m の畳み込みを 3 本の変換で組み直していた)。
// 長さ 2m の変換の位置 j は、4m の位置 i から「even_dft が対にする bit」を落としたもの
// (ctz(Lc) が奇数なら bit 0、偶数なら bit 1)。段の窓は、P_t[k] = R[k - bt] (R は idft の
// 出力) で、k = b * S_t + a (a <= (n-1)>>t, b < 2^t) の所だけ取り、ほかは 0 にする。
// 作業の領域は 1 回だけ確保して段で使い回す (段ごとの vector の確保と 0 埋めをしない)。
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <vector>
#include "neo/base/core/convolve/convolve.hpp"

namespace db2_compose_internal {
// 核 Conv が変換の口を持つか。持たなければ範囲の積の道に落ちる。
template <class Conv, class K> constexpr bool has_transforms= requires(K* p, const K* q) {
 Conv::dft(p, 2), Conv::idft(p, 2), Conv::even_dft(p, 2);
};

// db_compose.hpp と同じ道 (範囲の積だけ)。核に変換が無いときの控え。
template <class Conv, class K> std::vector<K> compose_range(const std::vector<K>& f, const std::vector<K>& g, int n, int levels) {
 std::vector<K> res(n, K());
 std::vector<std::vector<K>> qs(levels + 1);
 {
  std::vector<K> q(2 * n, K());
  for (int i= 0; i < n && i < int(g.size()); ++i) q[2 * i + 1]= -g[i];
  q[0]+= K(1);
  qs[0]= std::move(q);
 }
 for (int t= 0; t < levels; ++t) {
  const int mt= (n - 1) >> t, mn= mt >> 1;
  const int cols= (1 << t) + 1, stride= (1 << (t + 1)) + 1;
  const std::vector<K>& q= qs[t];
  std::vector<K> a(mt * stride + cols, K()), b(a.size(), K());
  for (int i= 0; i <= mt; ++i)
   for (int y= 0; y < cols; ++y) {
    a[i * stride + y]= q[i * cols + y];
    b[i * stride + y]= (i & 1) ? -q[i * cols + y] : q[i * cols + y];
   }
  std::vector<K> c(2 * a.size() - 1);
  convolve_range<Conv>(a.data(), int(a.size()), b.data(), int(b.size()), 0, int(c.size()), c.data());
  std::vector<K> next((mn + 1) * stride, K());
  for (int j= 0; j <= mn; ++j)
   for (int y= 0; y < stride; ++y) {
    const int pos= 2 * j * stride + y;
    if (pos < int(c.size())) next[j * stride + y]= c[pos];
   }
  qs[t + 1]= std::move(next);
 }
 std::vector<K> z(std::size_t(1) << levels, K());
 for (int k= 0; k < n && k < int(f.size()); ++k) z[k]= f[k];
 for (int t= levels - 1; t >= 0; --t) {
  const int mt= (n - 1) >> t, bt= mt & 1, mn= mt >> 1;
  const int w= 1 << (t + 1), cols_q= (1 << t) + 1;
  std::vector<K> r(std::size_t(mt + 1) * w, K());
  for (int j= 0; j <= mn; ++j)
   for (int u= 0; u < w; ++u) r[(2 * j + bt) * w + u]= z[j * w + u];
  const std::vector<K>& q= qs[t];
  const int len_q= mt * w + cols_q;
  std::vector<K> qt(len_q, K());
  for (int i= 0; i <= mt; ++i)
   for (int y= 0; y < cols_q; ++y) qt[i * w + y]= (i & 1) ? -q[i * cols_q + y] : q[i * cols_q + y];
  std::reverse(qt.begin(), qt.end());
  const int cols_new= 1 << t, lo= len_q - 1, hi= mt * w + (cols_new - 1) + len_q;
  std::vector<K> conv(hi - lo);
  convolve_range<Conv>(r.data(), int(r.size()), qt.data(), len_q, lo, hi, conv.data());
  std::vector<K> next(std::size_t(mt + 1) * cols_new, K());
  for (int i= 0; i <= mt; ++i)
   for (int u= 0; u < cols_new; ++u) {
    const int pos= i * w + u;
    if (pos < int(conv.size())) next[std::size_t(i) * cols_new + u]= conv[pos];
   }
  z= std::move(next);
 }
 for (int m= 0; m < n; ++m) res[m]= z[n - 1 - m];
 return res;
}

// 倍々の道。build は db_compose.hpp と同じで、各段の変換を qhat に残す。転置は 2 本の変換で進める。
template <class Conv, class K> std::vector<K> compose_doubling2(const std::vector<K>& f, const std::vector<K>& g, int n, int levels) {
 const int m= 1 << levels, Lc= 4 * m, half= 2 * m;
 const bool adjacent= ((levels + 2) & 1) != 0;  // ctz(Lc) の奇偶
 // 各段の変換 dft(Q_t, Lc)。
 std::vector<K> qhat(std::size_t(levels) * Lc);
 // 評価点 p を -p^{-1} に移す位置の置換。perm[i] の位置の値が、位置 i の評価点での Q_t(-z^{-1}) の値。
 std::vector<unsigned> perm(Lc);
 {
  const int e= levels + 2, D= (e & 1) ? (e - 1) / 2 : e / 2, top= 1 << (2 * D);
  // 位置 i の評価点の指数 (基数 4 の桁を逆順にした数。2 の指数が奇数なら最上位は 1 bit)。
  auto expo= [&](int x) {
   if (e & 1) {
    int b= x & 1, j= x >> 1, r= 0;
    for (int s= 0; s < D; ++s) r= (r << 2) | (j & 3), j>>= 2;
    return b * top + r;
   }
   int r= 0;
   for (int s= 0; s < D; ++s) r= (r << 2) | (x & 3), x>>= 2;
   return r;
  };
  // 指数 q の評価点の位置 (expo の逆)。
  auto position= [&](int q) {
   if (e & 1) {
    int b= q / top, r= q % top, j= 0;
    for (int s= 0; s < D; ++s) j= (j << 2) | (r & 3), r>>= 2;
    return 2 * j + b;
   }
   int j= 0;
   for (int s= 0; s < D; ++s) j= (j << 2) | (q & 3), q>>= 2;
   return j;
  };
  for (int i= 0; i < Lc; ++i) {
   const int q= expo(i);
   perm[i]= unsigned(position((half - q + Lc) % Lc));
  }
 }
 // 作業の領域。build の A、W を、転置の段では W を入力の配列 (2m) と窓、A を idft の出力に使う。
 std::vector<K> work(std::size_t(2) * Lc);
 K* const A= work.data();
 K* const W= A + Lc;
 // build。段 0: Q_0 = 1 - y g(x)。行 0 = 1、行 1 (index S_0 = 2m) が -g。
 A[0]= K(1);
 for (int i= 0; i < n && i < int(g.size()); ++i) A[half + i]= -g[i];
 for (int t= 0; t < levels; ++t) {
  Conv::dft(A, Lc);
  std::copy(A, A + Lc, qhat.begin() + std::size_t(t) * Lc);
  if (t + 1 >= levels) break;
  for (int i= 0; i < Lc; ++i) {
   const int j= adjacent ? (i ^ 1) : (i ^ 2);
   W[i]= A[i] * A[j];
  }
  Conv::even_dft(W, Lc);
  Conv::idft(W, half);
  const int mn= (n - 1) >> (t + 1);
  const std::size_t S2= std::size_t(1) << (levels - t), rows= std::size_t(1) << (t + 1);
  std::copy(W, W + half, A);
  for (std::size_t y= 0; y < rows; ++y)  // 歩幅の余り (x の上限より上) は 0 に戻す
   std::fill(A + y * S2 + (mn + 1), A + (y + 1) * S2, K());
  std::fill(A + 1, A + S2, K());  // 行 0 は 1 だけ
  A[half]= W[0] - K(1);  // 上端 (積の円環で行 0 に巻き付いたもの) を index half へ
  if (mn > 0) std::copy(W + 1, W + (mn + 1), A + half + 1);
  std::fill(A + half + (mn + 1), A + Lc, K());  // dft の値が残っている所を 0 に戻す
 }
 // 転置の段。cur は段 t+1 の答えの埋め込み (W[0..2m))、R は idft の出力 (A[0..Lc))。
 K* const cur= W;
 std::fill(cur, cur + half, K());
 for (int b= 0; b < n && b < m && b < int(f.size()); ++b) cur[2 * b]= f[b];
 for (int t= levels - 1; t >= 0; --t) {
  const int mt= (n - 1) >> t, bt= mt & 1;
  Conv::dft(cur, half);
  const K* const qt= qhat.data() + std::size_t(t) * Lc;
  for (int i= 0; i < Lc; ++i) {
   const int j= adjacent ? (i >> 1) : (((i >> 2) << 1) | (i & 1));
   A[i]= cur[j] * qt[perm[i]];
  }
  Conv::idft(A, Lc);
  const std::size_t S= std::size_t(1) << (levels - t + 1), rows= std::size_t(1) << t;
  for (std::size_t b= 0; b < rows; ++b) {
   const std::size_t base= b * S;
   if (bt) {  // P_t[k] = R[k - 1] (k = base + a。a = 0 で 1 つ前の位置に巻き戻る)
    cur[base]= base ? A[base - 1] : A[Lc - 1];
    std::copy(A + base, A + base + mt, cur + base + 1);
   } else {
    std::copy(A + base, A + base + (mt + 1), cur + base);
   }
   std::fill(cur + base + (mt + 1), cur + base + S, K());
  }
 }
 std::vector<K> res(n);
 const int bt0= (n - 1) & 1;
 for (int k= 0; k < n; ++k) {
  int idx= n - 1 - k - bt0;
  if (idx < 0) idx+= Lc;
  res[k]= A[idx];
 }
 return res;
}
}  // namespace db2_compose_internal

// f(g) mod x^n の先頭 n 項。g の定数項は 0。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> db2_compose(const std::vector<K>& f, const std::vector<K>& g, int n) {
 std::vector<K> res(n, K());
 if (n <= 0) return res;
 assert(g.empty() || g[0] == K());  // g(0) = 0
 bool zero= true;
 for (int i= 0; i < n && i < int(g.size()); ++i)
  if (g[i] != K()) zero= false;
 if (zero || f.empty()) {
  res[0]= f.empty() ? K() : f[0];
  return res;
 }
 int levels= 0;
 for (int m= n - 1; m; m>>= 1) ++levels;
 if constexpr (db2_compose_internal::has_transforms<kernel_t<Conv, K>, K>) {
  const int m= 1 << levels, Lc= 4 * m;
  if (n >= 32 && Lc <= (1 << 20)) return db2_compose_internal::compose_doubling2<kernel_t<Conv, K>>(f, g, n, levels);
 }
 return db2_compose_internal::compose_range<Conv>(f, g, n, levels);
}
