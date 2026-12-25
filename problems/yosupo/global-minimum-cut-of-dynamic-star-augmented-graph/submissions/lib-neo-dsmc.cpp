// NeoLibrary の DynamicStarMinCut (neo/algo/optimize/cut/DynamicStarMinCut.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。同じ問題の写し yosupo_425815.cpp と、入出力のほかは同じ中身。
#include <cstdint>
#include <vector>
#include "neo/algo/optimize/cut/DynamicStarMinCut.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, m, q;
  in >> n >> m >> q;
  std::vector<std::uint64_t> star(n);
  for (auto &w : star) in >> w;
  std::vector<DynamicStarCutEdge> edges(m);
  for (auto &e : edges) in >> e.u >> e.v >> e.weight;
  DynamicStarMinCut cut(n, edges, star);
  for (int i = 0; i < q; ++i) {
    int v;
    std::uint64_t w;
    in >> v >> w;
    out << cut.set_star_weight(v, w) << '\n';
  }
}
