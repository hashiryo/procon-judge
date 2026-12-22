#include "pj.hpp"
// Σ_{i=0}^{K} C(N, i) mod 998244353 (T <= 200000、0 <= K <= N <= 200000)。
// neo の BinomialPrefixSum (√N 間隔の格子の値と、内積 2 回) で、クエリを来た順に答える。入出力は Scanner と Printer。
#include "neo/algo/count/nt/binomial_prefix_sum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"

using Z = ZMod<998244353>;

signed main() {
  Scanner in;
  Printer out;
  int t;
  in >> t;
  const BinomialPrefixSum<Z> s(200000);
  while (t--) {
    int n, k;
    in >> n >> k;
    out << s(n, k).val() << '\n';
  }
  out.flush();
}
