#include "pj.hpp"
// NeoLibrary の FactorialLarge (sample_points_shift で (kB)! の表を作る) で n! を求める。
// 問いが T <= 100000 本あるので、B = 2^11 (表 487425 項、問い 1 本あたり B/2 = 1024 回まで) にした。
// 1 問あたり O(B) の素直な形で、問い 1 本を log 時間にする形は lib-neo-faclarge-prod.cpp にある。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial_large.hpp"

using Mint = ZMod<998244353>;

signed main() {
  FastScanner in;
  const int T = in.next_i32();
  vector<u32> ns(T);
  for (auto& x : ns) x = (u32)in.next_int();
  const FactorialLarge<Mint> fac(11);
  vector<u32> ans(T);
  for (int t = 0; t < T; ++t) ans[t] = fac.fact(ns[t]).val();
  print_all(ans);
}
