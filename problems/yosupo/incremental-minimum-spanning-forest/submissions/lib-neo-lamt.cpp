#include "pj.hpp"
// Library Checker の graph/incremental_minimum_spanning_forest を、遅延反対独占木の
// 増加 MSF (NeoLibrary の neo/base/ds/tree/LazyAntiMonopolyTree.hpp) で解く。辺を入れるたびに、
// 2 つの成分を結んだら -1、捨てたら i、差し替えたら外した辺の番号が返る。
// 入出力は NeoLibrary の Scanner と Printer (neo/base/core/io/) で行う。
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/tree/LazyAntiMonopolyTree.hpp"

signed main() {
  Scanner in;
  Printer out;
  int n, m;
  in >> n >> m;
  LazyAntiMonopolyTree<int> lamt(n);
  for (int i = 0; i < m; ++i) {
    int u, v, w;
    in >> u >> v >> w;
    out << lamt.insert(u, v, w) << (i + 1 < m ? ' ' : '\n');
  }
}
