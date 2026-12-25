// NeoLibrary の find_odd_cycle (neo/algo/decide/graph/find_odd_cycle.hpp) を使う。各ケースについて
// 奇数長の閉路があれば頂点の列を 1 つ出し、無ければ -1 を出す。入出力は NeoLibrary の Scanner と Printer。
#include <array>
#include <vector>
#include "neo/algo/decide/graph/find_odd_cycle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int t;
  in >> t;
  for (int ti = 0; ti < t; ++ti) {
    int n, m;
    in >> n >> m;
    std::vector<std::array<int, 2>> es(m);
    for (int i = 0; i < m; ++i) {
      int a, b;
      in >> a >> b;
      es[i] = {a - 1, b - 1};
    }
    const auto c = find_odd_cycle(n, es);
    if (!c) {
      out << -1 << '\n';
      continue;
    }
    const int k = int(c->vertex.size());
    out << k << '\n';
    for (int i = 0; i < k; ++i) {
      if (i) out << ' ';
      out << c->vertex[i] + 1;
    }
    out << '\n';
  }
}
