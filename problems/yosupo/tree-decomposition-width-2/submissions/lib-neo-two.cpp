// NeoLibrary の tree_decomposition_width_two (neo/algo/decide/graph/tree_decomposition_width_two.hpp、sirkit の写し) を使う。
// 入出力は NeoLibrary の Scanner と Printer。同じ問題の写し yosupo_425827.cpp と、入出力のほかは同じ中身。
#include <string>
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/tree_decomposition_width_two.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::string p, tw;
  int n, m;
  in >> p >> tw >> n >> m;
  std::vector<std::pair<int, int>> edges(m);
  for (auto &[u, v] : edges) in >> u >> v, --u, --v;
  const auto result = tree_decomposition_width_two(n, edges);
  if (!result) {
    out << "-1\n";
    return 0;
  }
  out << "s td " << result->bags.size() << ' ' << result->width << ' ' << n << '\n';
  for (std::size_t i = 0; i < result->bags.size(); ++i) {
    const auto &bag = result->bags[i];
    out << "b " << i + 1;
    for (int j = 0; j < bag.size; ++j) out << ' ' << bag.vertices[j] + 1;
    out << '\n';
  }
  for (const auto &[u, v] : result->tree_edges) out << u + 1 << ' ' << v + 1 << '\n';
}
