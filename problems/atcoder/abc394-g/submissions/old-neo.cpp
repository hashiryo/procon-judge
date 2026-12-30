// 比べる相手。NeoLibrary の 2026-12-30 までの KruskalReconstructionTree (_shared/old-neo/kruskal_reconstruction_tree.hpp に写し) を使う。
// 中身は同じ問題の lib-neo.cpp と同じ。
#include <algorithm>
#include <cstdint>
#include <vector>
#include "_shared/old-neo/kruskal_reconstruction_tree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int h, w;
  in >> h >> w;
  std::vector<int> floors(h * w);
  in >> floors;
  std::vector<old_neo::SpanningTreeEdge> edges;
  edges.reserve(2 * h * w);
  for (int row = 0; row < h; ++row)
    for (int col = 0; col < w; ++col) {
      const int v = row * w + col;
      if (row + 1 < h) edges.push_back({v, v + w, std::min(floors[v], floors[v + w])});
      if (col + 1 < w) edges.push_back({v, v + 1, std::min(floors[v], floors[v + 1])});
    }
  const old_neo::KruskalReconstructionTree forest(h * w, edges, old_neo::KruskalOrder::decreasing);
  int q;
  in >> q;
  while (q--) {
    int a, b, y, c, d, z;
    in >> a >> b >> y >> c >> d >> z;
    const int from = (a - 1) * w + b - 1, to = (c - 1) * w + d - 1;
    const std::int64_t lower = std::min(y, z);
    const auto maximum_floor = forest.merge_weight(from, to).value_or(lower);
    out << std::int64_t(y) + z - 2 * std::min(lower, maximum_floor) << '\n';
  }
}
