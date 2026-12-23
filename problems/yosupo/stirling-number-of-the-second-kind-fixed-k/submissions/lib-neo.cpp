// NeoLibrary の fps::pow で第 2 種スターリング数を出す。
// 指数型母関数 Σ_n S(n,k) x^n/n! = (e^x - 1)^k / k! から、S(n,k) = n!/k! [x^n] (e^x - 1)^k。
// e^x - 1 の先頭 n+1 項を作って k 乗し、n = k..N の係数を n!/k! 倍して並べる。
// Library Checker のテストデータは N <= 500000。写し (yosupo_243208.cpp) は Π_{i=0}^{K-1} (x-i) を
// 反転して逆元を取る形で、算法は違う (こちらは log と exp を通す)。
// 入力は NeoLibrary の Scanner、出力は PrinterSimd (neo/base/core/io/) で行う (lib-neo-prod.cpp、lib-neo-switch.cpp と同じ)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/poly/fps.hpp"

using Mint = ZMod<998244353>;

signed main() {
  Scanner in;
  PrinterSimd out;
  int n, k;
  in >> n >> k;
  const int N = n + 1;
  std::vector<Mint> fact(N), ifact(N);
  fact[0] = 1;
  for (int i = 1; i < N; ++i) fact[i] = fact[i - 1] * Mint(i);
  ifact[N - 1] = fact[N - 1].inv();
  for (int i = N - 1; i > 0; --i) ifact[i - 1] = ifact[i] * Mint(i);
  // e^x - 1 = Σ_{i>=1} x^i / i!
  std::vector<Mint> f(N);
  for (int i = 1; i < N; ++i) f[i] = ifact[i];
  const std::vector<Mint> g = fps::pow(f, (unsigned long long)k, N);
  const Mint ik = ifact[k];
  std::vector<Mint> ans(n - k + 1);
  for (int i = k; i <= n; ++i) ans[i - k] = g[i] * fact[i] * ik;
  out.print(ans);
}
