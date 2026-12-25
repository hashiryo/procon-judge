// NeoLibrary の KruskalReconstructionTree (neo/algo/optimize/spanning/kruskal_reconstruction_tree.hpp、sirkit の写し) を使う。
// 隣り合う区画の間に重み min(F_u, F_v) の辺を張り、重い辺から併合した再構成木で 2 区画が初めて同じ成分に入る重みを引く。
// 2 区画を繋ぐ通路の階の上限 (経路の最小の高さの最大) がその重みで、答えは Y + Z - 2 * min(min(Y, Z), 重み)。
// 入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <algorithm>
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/algo/optimize/spanning/kruskal_reconstruction_tree.hpp"
int main() {
  Scanner in;
  Printer out;
  int h, w;
  in >> h >> w;
  std::vector<int> floors(h * w);
  in >> floors;
  std::vector<SpanningTreeEdge> edges;
  edges.reserve(2 * h * w);
  for (int row = 0; row < h; ++row)
    for (int col = 0; col < w; ++col) {
      const int v = row * w + col;
      if (row + 1 < h) edges.push_back({v, v + w, std::min(floors[v], floors[v + w])});
      if (col + 1 < w) edges.push_back({v, v + 1, std::min(floors[v], floors[v + 1])});
    }
  const KruskalReconstructionTree forest(h * w, edges, KruskalOrder::decreasing);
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
