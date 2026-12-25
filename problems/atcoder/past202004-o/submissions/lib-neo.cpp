// NeoLibrary の minimum_spanning_forest_sensitivity (neo/algo/optimize/spanning/mst_sensitivity.hpp、sirkit の写し) を使う。
// 最小全域森の辺と、辺ごとの交換する辺を求める。森の辺 i の答えは全域木の重みの和で、森に含まれない辺 i の答えは
// 和から交換する木辺 (i を強制するとき除く辺) の重みを引き、i の重みを足したもの。入出力は NeoLibrary の Scanner と Printer。
// 中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/algo/optimize/spanning/mst_sensitivity.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, m;
  in >> n >> m;
  std::vector<SpanningTreeEdge> edges(m);
  for (auto& [u, v, weight] : edges) {
    in >> u >> v >> weight;
    --u, --v;
  }
  const auto result = minimum_spanning_forest_sensitivity(n, edges);
  std::int64_t total = 0;
  std::vector<bool> selected(m, false);
  for (const auto id : result.forest) {
    total += edges[id].weight;
    selected[id] = true;
  }
  for (int i = 0; i < m; ++i) {
    if (selected[i]) {
      out << total << '\n';
    } else {
      const auto remove = result.exchange[i].value();
      out << total - edges[remove].weight + edges[i].weight << '\n';
    }
  }
}
