// 彩色多項式を、NeoLibrary の chromatic_polynomial (法 998244353 の ZMod) で解く。
#include "pj.hpp"
#include <array>
#include <vector>
#include "neo/algo/count/graph/chromatic_polynomial.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  std::vector<std::array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) must_scan(scanf("%d %d", &es[i][0], &es[i][1]), 2);
  const auto poly = chromatic_polynomial<ZMod<998244353>>(n, es);
  std::vector<unsigned> out(n + 1);
  for (int i = 0; i <= n; ++i) out[i] = poly[i].val();
  print_all(out, ' ');
  return 0;
}
