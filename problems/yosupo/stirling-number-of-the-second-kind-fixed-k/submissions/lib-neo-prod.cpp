#include "pj.hpp"
// NeoLibrary の poly_product で Π_{i=1}^{K} (1 - i x) を作り、その逆元で第 2 種スターリング数を出す。
// Σ_{n>=0} S(n+K, K) x^n = 1 / Π_{i=1}^{K} (1 - i x) なので、n = K..N の答えは逆元の 0..N-K 次の係数。
// 今の lib-neo.cpp は (e^x - 1)^K を fps::pow (log と exp の 2 回の Newton) で作る。こちらは積の木と逆元 1 回で済む。
// 逆元の 0..N-K 次しか要らないので、積は 0..N-K 次までに切り詰めて作る (poly_product の len)。
// K = 0 のときは積が 1 になり、逆元は 1 のあとが 0 の列になる。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int n, k;
  must_scan(scanf("%d %d", &n, &k), 2);
  const int len = n - k + 1;
  vector<vector<Mint>> fs(k);
  for (int i = 0; i < k; ++i) fs[i] = {Mint(1), -Mint(i + 1)};
  const vector<Mint> p = poly_product(std::move(fs), len);
  const vector<Mint> q = fps::inv(p, len);
  vector<u32> ans(len);
  for (int i = 0; i < len; ++i) ans[i] = q[i].val();
  print_all(ans, ' ');
}
