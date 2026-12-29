#pragma once
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/graph/EdgeRange.hpp"
// 後退解析の詰めた形。終局から幅優先で進めることは基本形と同じで、配列と辺の走査を減らす。
//   - out_degree を length の領域に取り、未解決のうちは残りの子の数、解決したら終局までの手数に使う。
//   - EdgeRange から逆向きの CSR を組むとき、入次数と出次数を同じ 1 回の走査で数える。
//   - 幅優先のキューは reserve で場所だけ取り、詰めた分だけ触る。
//   - 解決した局面が勝ちか負けかで逆引きのコールバックを分け、辺のたびの分岐を 1 つ減らす。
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
  res.length = std::move(out_degree);
  res.move.resize(n);
  std::vector<int> que;
  que.reserve(n);
  for (int v = 0; v < n; ++v)
    if (res.length[v] == 0) res.result[v] = -1, res.move[v] = -1, que.push_back(v);
  for (std::size_t qh = 0; qh < que.size(); ++qh) {
    const int v = que[qh], len1 = res.length[v] + 1;
    if (res.result[v] < 0) {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        res.result[u] = 1, res.length[u] = len1, res.move[u] = v, que.push_back(u);
      });
    } else {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        if (--res.length[u] == 0) res.result[u] = -1, res.length[u] = len1, res.move[u] = v, que.push_back(u);
      });
    }
  }
  for (int v = 0; v < n; ++v) {
    if (res.result[v] != 0) continue;
    for_each_pred(v, [&](int u) {
      if (res.result[u] == 0) res.length[u] = -1, res.move[u] = v;
    });
  }
  return res;
}
}  // namespace retrograde_analysis_internal
template <EdgeRange Es>
RetrogradeResult retrograde_analysis(int n, const Es& es) {
  std::vector<int> out_degree(n, 0);
  std::vector<int> start(n + 1, 0);
  for (const auto& e : es) {
    const auto& [u, v] = e;
    ++out_degree[u];
    ++start[v];
  }
  for (int x = 0; x < n; ++x) start[x + 1] += start[x];
  std::vector<int> pred(es.size());
  for (std::size_t i = es.size(); i--;) {
    const auto& [u, v] = es[i];
    pred[--start[v]] = u;
  }
  return retrograde_analysis_internal::solve(n, std::move(out_degree), [&](int v, const auto& f) {
    for (int i = start[v], e = start[v + 1]; i < e; ++i) f(pred[i]);
  });
}
template <class ForEachPred>
RetrogradeResult retrograde_analysis(std::vector<int> out_degree, const ForEachPred& for_each_pred) {
  // out_degree の size は、移す前に読む (同じ呼び出しの引数に size() と move を並べると、移したあとに読む順がある)。
  const int n = int(out_degree.size());
  return retrograde_analysis_internal::solve(n, std::move(out_degree), for_each_pred);
}
