// 答えは (1+3x+x^2)^{2N} の x^{N-1} の係数を N で割ったもの。初めの 12 項を短い多項式の冪で作り、NeoLibrary の p_recursive::guess
// (neo/algo/compute/poly/p_recursive_guess.hpp) で 2 階 1 次の多項式係数の漸化式を当てはめ、p_recursive::nth で第 N-1 項を
// √N 近くの手間で求める。lib-neo.cpp は同じ係数を疎な冪級数の冪で O(N) で求める。入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/algo/compute/poly/p_recursive.hpp"
#include "neo/algo/compute/poly/p_recursive_guess.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using Z = ZMod<998244353>;
int main() {
  Scanner in;
  Printer out;
  long long n;
  in >> n;
  constexpr int L = 12;
  const auto mul = [](const std::vector<Z> &a, const std::vector<Z> &b) {
    std::vector<Z> c(L, Z(0));
    for (int i = 0; i < L; ++i)
      for (int j = 0; i + j < L; ++j) c[i + j] += a[i] * b[j];
    return c;
  };
  std::vector<Z> base(L, Z(0)), head(L, Z(0));
  base[0] = Z(1), base[1] = Z(3), base[2] = Z(1), head[0] = Z(1);
  for (long long e = 2 * n; e; e >>= 1, base = mul(base, base))
    if (e & 1) head = mul(head, base);
  Z c;
  if (n - 1 < L) c = head[n - 1];
  else {
    const auto p = p_recursive::guess(head, 2, 1);
    c = p_recursive::nth<Ntt>(*p, {head[0], head[1]}, (unsigned long long)(n - 1));
  }
  out << c / Z(n) << '\n';
}
