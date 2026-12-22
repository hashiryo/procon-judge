#pragma once
// 時間の内訳を見る実験。商を求める計算を 4 回余分に回す。
// 既定の核 (ntt.hpp が選ぶ AVX2。x86 は intrinsics、arm は SIMDe) で回す。
// 実験中の単独の NTT の核 (3 本目、AVX2) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/poly_divmod_fast.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g, q, r, keep;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() {
  auto qr= poly_divmod_fast(f, g);
  q.swap(qr.first), r.swap(qr.second);
  const int n= int(f.size()), m= int(g.size());
  if (n < m) return;
  const int d= m - 1, k= n - d, nb= std::min(m, k);
  std::vector<Z> w(k + nb), t(k);
  std::reverse_copy(f.begin() + d, f.end(), w.begin()), std::reverse_copy(g.end() - nb, g.end(), w.begin() + k);
  for (int i= 0; i < 4; ++i) fps::fps_internal::div_to<convolve_internal::Auto>(w.data(), k, w.data() + k, nb, k, t.data());
  keep.swap(t);
 }

 std::vector<i64> quotient() const { return conv(q); }
 std::vector<i64> remainder() const { return conv(r); }

 private:
 static std::vector<i64> conv(const std::vector<Z>& v) {
  std::vector<i64> w(v.size());
  for (size_t i= 0; i < v.size(); ++i) w[i]= v[i].val();
  return w;
 }
};
