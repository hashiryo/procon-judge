#pragma once
// 時間の内訳を見る実験。商と余りの配列を、測る前に確保して触っておく。
// 既定の核 (ntt.hpp が選ぶ AVX2。x86 は intrinsics、arm は SIMDe) で回す。
// 実験中の単独の NTT の核 (3 本目、AVX2) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/poly_divmod_fast.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g, q, r;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
  if (f.size() >= g.size()) q.resize(f.size() - g.size() + 1), r.resize(g.size() - 1);
 }

 void run() {
  if (f.size() < g.size()) return r= f, void();
  const int n= int(f.size()), m= int(g.size());
  const int d= m - 1, k= n - d, nb= std::min(m, k);
  {
   fps::fps_internal::Buf<Z> w(k + nb);
   std::reverse_copy(f.begin() + d, f.end(), w.begin()), std::reverse_copy(g.end() - nb, g.end(), w.begin() + k);
   fps::fps_internal::div_to<convolve_internal::Auto>(w.data(), k, w.data() + k, nb, k, q.data());
  }
  std::reverse(q.begin(), q.end());
  if (d) poly_divmod_fast_internal::remainder<convolve_internal::Auto>(f.data(), n, g.data(), d, q.data(), k, r.data());
  while (!r.empty() && r.back() == Z()) r.pop_back();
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
