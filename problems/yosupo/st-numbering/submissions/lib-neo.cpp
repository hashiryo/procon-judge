// Library Checker の graph/st_numbering を、NeoLibrary の st_numbering
// (neo/algo/decide/graph/st_numbering.hpp) で解く。頂点の順列 p を、p の小さい側から大きい側へ
// 辺を向けたとき、どの頂点も s から t へのパスに載るように作る (s が 0、t が n - 1)。
// st_numbering は Lempel–Even–Cederbaum の方法で番号付けを作り、st 順序が無ければ空を返す。
// 出力は Yes のあとに頂点ごとの番号 (0 始まり) を 1 行に並べ、無ければ No (問題の形)。
// 写し (yosupo_262729.cpp) は同じ方法で、打ち切りの 3 つも同じ形。入出力は NeoLibrary の Scanner と Printer。
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/st_numbering.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int tests;
  in >> tests;
  std::vector<std::pair<int, int>> edges;
  while (tests--) {
    int n, m, s, t;
    in >> n >> m >> s >> t;
    edges.resize(m);
    in >> edges;
    const std::vector<int> pos = st_numbering(n, edges, s, t);
    if (pos.empty()) {
      out << "No\n";
      continue;
    }
    out << "Yes\n" << pos << '\n';
  }
}
