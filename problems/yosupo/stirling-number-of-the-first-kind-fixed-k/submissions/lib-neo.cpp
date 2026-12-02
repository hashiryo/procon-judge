#include "pj.hpp"
// NeoLibrary の fps::pow で第 1 種スターリング数 (符号つき) を出す。
// 指数型母関数 Σ_n s(n,k) x^n/n! = (log(1+x))^k / k! から、s(n,k) = n!/k! [x^n] (log(1+x))^k。
// log(1+x) の先頭 n+1 項を作って k 乗し、n = k..N の係数を n!/k! 倍して並べる。
// Library Checker のテストデータは N <= 500000。写し (yosupo_406198.cpp) は -log(1-x) の k 乗に
// (-1)^{n+k} を掛ける形で、方式は同じ (先頭が 0 でないので x を外して log と exp を通す)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int n, k;
  must_scan(scanf("%d %d", &n, &k), 2);
  const int N = n + 1;
  vector<Mint> fact(N), ifact(N);
  fact[0] = 1;
  for (int i = 1; i < N; ++i) fact[i] = fact[i - 1] * Mint(i);
  ifact[N - 1] = fact[N - 1].inv();
  for (int i = N - 1; i > 0; --i) ifact[i - 1] = ifact[i] * Mint(i);
  // log(1+x) = x - x^2/2 + x^3/3 - ...
  vector<Mint> f(N);
  for (int i = 1; i < N; ++i) f[i] = (i & 1) ? ifact[i] * fact[i - 1] : -(ifact[i] * fact[i - 1]);
  const vector<Mint> g = fps::pow(f, (unsigned long long)k, N);
  const Mint ik = ifact[k];
  vector<u32> ans(n - k + 1);
  for (int i = k; i <= n; ++i) ans[i - k] = (g[i] * fact[i] * ik).val();
  print_all(ans, ' ');
}
