#include "pj.hpp"
// NeoLibrary の sample_points_eval と sample_points_interpolate で解く。
// f を 0, 1, ..., N-1 で評価して前からの和を取ると g(0), g(1), ..., g(N) の N+1 個が並ぶ。
// その N+1 点を補間して、g の係数に戻す。どちらも階乗の冪の基底を経由する O(N log^2 N)。
// 写し (yosupo_409571.cpp) は、g の係数を Bernoulli 数 (y/(e^y-1) の係数) との積で直接作る。
// もう 1 つの参照 (Library Checker の evaluation_interpolation.cpp) は、0, ..., N の N+1 点の
// 多点評価と補間で同じ形をしており、こちらは f の評価を N 点で済ませる。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/sample_shift.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  const vector<i64> a = read_ints(n);
  vector<Mint> f(n);
  for (int i = 0; i < n; ++i) f[i] = a[i];
  // y[i] = f(i) (i < n)。前からの和で g(0), ..., g(n) を作る。
  const vector<Mint> y = sample_points_eval(f, n);
  vector<Mint> g(n + 1);
  for (int i = 0; i < n; ++i) g[i + 1] = g[i] + y[i];
  // n+1 点の補間で、g の係数 (n 次以下) に戻す。
  const vector<Mint> c = sample_points_interpolate(g);
  vector<u32> ans(n + 1);
  for (int i = 0; i <= n; ++i) ans[i] = c[i].val();
  print_all(ans, ' ');
}
