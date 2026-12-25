#include "pj.hpp"
// LOJ 138. Σ_{i=0}^{n} i^{k1} floor((a i + b)/c)^{k2} mod 1e9+7 (T <= 1000、k1, k2 <= 9)。
//
// neo の FloorSumPower は i = 0 から n-1 までの和なので、n+1 項を渡す。
#include "neo/base/core/nt/floor_sum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner scanner;

using Z = ZMod<1000000007>;

signed main() {
  int t;
  scanner >> t;
  string out;
  out.reserve((size_t)t * 11);
  while (t--) {
    long long n, a, b, c;
    int k1, k2;
    scanner >> n >> a >> b >> c >> k1 >> k2;
    const auto table = FloorSumPower<Z, 9, 9>::solve(n + 1, a, b, c, k1, k2);
    out += to_string(table[k1][k2].val());
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
