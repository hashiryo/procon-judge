#include "pj.hpp"
// NeoLibrary の FactorialLarge (sample_points_shift で (kB)! の表を作る) で n! を求める。
// B = 2^15、表は 30465 項。T <= 5 問なので、端数は 1 問ごとに B/2 回まで掛ける。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial_large.hpp"

using Mint = ZMod<998244353>;

signed main() {
  FastScanner in;
  const int T = in.next_i32();
  vector<u32> ns(T);
  for (auto& x : ns) x = (u32)in.next_int();
  const FactorialLarge<Mint> fac(15);
  vector<u32> ans(T);
  for (int t = 0; t < T; ++t) ans[t] = fac.fact(ns[t]).val();
  print_all(ans);
}
