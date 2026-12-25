// NeoLibrary の DynamicBitset (neo/base/ds/range/DynamicBitset.hpp、sirkit の写し) を使う。
// 各行をビット列にして、辺 (u, v) (u < v) ごとに 2 行の AND の 1 の数 (共通の隣) を足し、三角形ごとに 3 回数えているので 3 で割る。
// 入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/DynamicBitset.hpp"
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<DynamicBitset> graph;
  graph.reserve(n);
  for (int i = 0; i < n; ++i) {
    std::string row;
    in >> row;
    graph.emplace_back(row);
  }
  std::int64_t total = 0;
  for (int u = 0; u < n; ++u)
    for (int v = u + 1; v < n; ++v)
      if (graph[u].test(n - 1 - v)) total += static_cast<std::int64_t>(graph[u].intersection_count(graph[v]));
  out << total / 3 << '\n';
}
