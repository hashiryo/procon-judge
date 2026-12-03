#include "pj.hpp"
// NeoLibrary の linear_recurrence_range で、線形漸化式の第 k 項から m 項を出す。
// Q(x) = 1 - Σ c_j x^j、P = (A Q) mod x^d として、1/Q の [x^k] のまわりを偶奇に分けて
// 半分ずつ下ろし (Bostan–Mori の範囲版)、P との積で窓を取る。
// Library Checker のテストデータは d <= 100000、k <= 10^18、M <= 500000、mod 998244353。
// 写し (yosupo_391482.cpp) は Bostan–Mori の範囲版を範囲の逆級数 (quo_range、__inv_range) で取る形で、
// 同じ 1/Q の窓を 1 段あたりの積の数を抑えて下ろす (1/(E O) を再帰して E と O を後から掛ける)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/algo/compute/poly/linear_recurrence.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int d, m;
  long long k;
  must_scan(scanf("%d %lld %d", &d, &k, &m), 3);
  vector<Mint> a(d), c(d);
  for (auto &x : a) {
    u32 v;
    must_scan(scanf("%u", &v), 1);
    x = Mint(v);
  }
  for (auto &x : c) {
    u32 v;
    must_scan(scanf("%u", &v), 1);
    x = Mint(v);
  }
  const auto ans = linear_recurrence_range<Mint>(c, a, (unsigned long long)k, m);
  vector<u32> out(m);
  for (int i = 0; i < m; ++i) out[i] = ans[i].val();
  print_all(out, ' ');
}
