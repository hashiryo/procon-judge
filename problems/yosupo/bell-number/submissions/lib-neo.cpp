#include "pj.hpp"
// NeoLibrary の fps::exp でベル数を出す。B(x) = exp(e^x - 1) の係数を n + 1 項求め、
// B_i = i! [x^i] B(x) で戻す。Library Checker のテストデータは n <= 500000。
// 写し (yosupo_406022.cpp) は NTT と FPS を 1 ファイルに畳んだもので、方式は同じ exp。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  const int N = n + 1;
  // e^x - 1 = Σ_{i>=1} x^i / i! と、i! の表。
  vector<Mint> fact(N), ifact(N);
  fact[0] = 1;
  for (int i = 1; i < N; ++i) fact[i] = fact[i - 1] * Mint(i);
  ifact[N - 1] = fact[N - 1].inv();
  for (int i = N - 1; i > 0; --i) ifact[i - 1] = ifact[i] * Mint(i);
  vector<Mint> f(N);
  for (int i = 1; i < N; ++i) f[i] = ifact[i];
  const vector<Mint> g = fps::exp(f, N);
  vector<u32> ans(N);
  for (int i = 0; i < N; ++i) ans[i] = (g[i] * fact[i]).val();
  print_all(ans, ' ');
}
