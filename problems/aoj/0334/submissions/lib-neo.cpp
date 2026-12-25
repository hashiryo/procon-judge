// 辞書順の最大二部マッチングの verify。NeoLibrary の BipartiteMatching と make_lexicographic で解く。
#include "pj.hpp"
#include <array>
#include <vector>
#include "neo/algo/optimize/matching/BipartiteMatching.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;

signed main() {
  int N;
  in >> N;
  const int L = N - 1;
  std::vector<std::array<int, 2>> es;
  for (int i = 0; i < L; ++i)
    for (int j = 0; j < L; ++j) {
      int x;
      in >> x;
      if (x) es.push_back({j, i});
    }
  BipartiteMatching bm(L, L, es);
  bm.make_lexicographic();
  if (bm.size() < L) {
    out << "no\n";
    return 0;
  }
  out << "yes\n";
  for (int i = 0; i < L; ++i) out << bm.mate(i) - L + 1 << '\n';
  return 0;
}
