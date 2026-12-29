#pragma once
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/graph/EdgeRange.hpp"
#include "neo/base/core/graph/adjacency.hpp"
// 後退解析の基本形。逆向きの辺を CSR に詰めて、終局 (手が無い局面) から幅優先で進める。
// 局面 u から辺 u -> v で v へ進めるゲーム (手番は交互、動けない手番が負け) の勝敗を、終局から逆にたどって求める。
// キューは幅優先なので、勝ちは最短の手数、負けは最長の手数になり、決まらない局面は引き分けになる。
struct RetrogradeResult {
  std::vector<signed char> result;  // +1: 手番の勝ち、-1: 手番の負け、0: 引き分け
  std::vector<int> length;          // 勝つ側は最短、負ける側は最長に指したときの、終局までの手数。引き分けは -1
  std::vector<int> move;            // 最善の次の局面。手が無い局面は -1。引き分けの局面では、引き分けを保つ次の局面
};
namespace retrograde_analysis_internal {
template <class ForEachPred>
RetrogradeResult solve(int n, std::vector<int> out_degree, const ForEachPred& for_each_pred) {
  RetrogradeResult res;
  res.result.assign(n, 0);
  res.length.assign(n, -1);
  res.move.assign(n, -1);
  std::vector<int> remaining = std::move(out_degree);
  std::vector<int> que(n);
  int qh = 0, qt = 0;
  for (int v = 0; v < n; ++v)
    if (remaining[v] == 0) res.result[v] = -1, res.length[v] = 0, que[qt++] = v;
  while (qh < qt) {
    const int v = que[qh++], len1 = res.length[v] + 1;
    if (res.result[v] < 0) {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        res.result[u] = 1, res.length[u] = len1, res.move[u] = v, que[qt++] = u;
      });
    } else {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        if (--remaining[u] == 0) res.result[u] = -1, res.length[u] = len1, res.move[u] = v, que[qt++] = u;
      });
    }
  }
  for (int v = 0; v < n; ++v) {
    if (res.result[v] != 0) continue;
    for_each_pred(v, [&](int u) {
      if (res.result[u] == 0) res.move[u] = v;
    });
  }
  return res;
}
}  // namespace retrograde_analysis_internal
template <EdgeRange Es>
RetrogradeResult retrograde_analysis(int n, const Es& es) {
  std::vector<int> out_degree(n, 0);
  for (const auto& e : es) {
    const auto& [u, v] = e;
    ++out_degree[u];
  }
  const auto rev = adjacency_vertex(n, es, Dir::backward);
  return retrograde_analysis_internal::solve(n, std::move(out_degree), [&](int v, const auto& f) {
    for (const int u : rev[v]) f(u);
  });
}
template <class ForEachPred>
RetrogradeResult retrograde_analysis(std::vector<int> out_degree, const ForEachPred& for_each_pred) {
  // out_degree の size は、移す前に読む (同じ呼び出しの引数に size() と move を並べると、移したあとに読む順がある)。
  const int n = int(out_degree.size());
  return retrograde_analysis_internal::solve(n, std::move(out_degree), for_each_pred);
}
