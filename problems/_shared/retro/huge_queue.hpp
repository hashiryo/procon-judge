#pragma once
#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>
#include "neo/base/core/graph/EdgeRange.hpp"
#include "neo/base/core/util/mmap_alloc.hpp"
// 後退解析の詰めた形に、作業用の配列を 1 つの領域にまとめて huge page を頼む形を加えたもの。
// 中身は compact_queue.hpp と同じ。逆向きの CSR とキューを 1 つの RawRegion に取り、512 KB 以上なら
// Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む。
struct RetrogradeResult {
  std::vector<signed char> result;  // +1: 手番の勝ち、-1: 手番の負け、0: 引き分け
  std::vector<int> length;          // 勝つ側は最短、負ける側は最長に指したときの、終局までの手数。引き分けは -1
  std::vector<int> move;            // 最善の次の局面。手が無い局面は -1。引き分けの局面では、引き分けを保つ次の局面
};
namespace retrograde_analysis_internal {
template <class ForEachPred>
RetrogradeResult solve(int n, std::vector<int> out_degree, int* que, const ForEachPred& for_each_pred) {
  RetrogradeResult res;
  res.result.assign(n, 0);
  res.length = std::move(out_degree);
  res.move.resize(n);
  int qt = 0;
  for (int v = 0; v < n; ++v)
    if (res.length[v] == 0) res.result[v] = -1, res.move[v] = -1, que[qt++] = v;
  for (int qh = 0; qh < qt; ++qh) {
    const int v = que[qh], len1 = res.length[v] + 1;
    if (res.result[v] < 0) {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        res.result[u] = 1, res.length[u] = len1, res.move[u] = v, que[qt++] = u;
      });
    } else {
      for_each_pred(v, [&](int u) {
        if (res.result[u] != 0) return;
        if (--res.length[u] == 0) res.result[u] = -1, res.length[u] = len1, res.move[u] = v, que[qt++] = u;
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
using region_type = alloc_internal::RawRegion<int, false, false, std::size_t(1) << 19>;
}  // namespace retrograde_analysis_internal
template <EdgeRange Es>
RetrogradeResult retrograde_analysis(int n, const Es& es) {
  using retrograde_analysis_internal::region_type;
  const std::size_t m = es.size();
  auto W = [](std::size_t x) { return (x + 15) & ~std::size_t(15); };
  region_type buf(W(std::size_t(n) + 1) + W(m) + W(n));
  int* cur = buf.get();
  int* start = cur;
  cur += W(std::size_t(n) + 1);
  int* pred = cur;
  cur += W(m);
  int* que = cur;
  std::vector<int> out_degree(n, 0);
  std::memset(start, 0, std::size_t(n + 1) * sizeof(int));
  for (const auto& e : es) {
    const auto& [u, v] = e;
    ++out_degree[u];
    ++start[v];
  }
  for (int x = 0; x < n; ++x) start[x + 1] += start[x];
  for (std::size_t i = m; i--;) {
    const auto& [u, v] = es[i];
    pred[--start[v]] = u;
  }
  return retrograde_analysis_internal::solve(n, std::move(out_degree), que, [&](int v, const auto& f) {
    for (int i = start[v], e = start[v + 1]; i < e; ++i) f(pred[i]);
  });
}
template <class ForEachPred>
RetrogradeResult retrograde_analysis(std::vector<int> out_degree, const ForEachPred& for_each_pred) {
  using retrograde_analysis_internal::region_type;
  const int n = int(out_degree.size());
  auto W = [](std::size_t x) { return (x + 15) & ~std::size_t(15); };
  region_type buf(W(n));
  int* que = buf.get();
  return retrograde_analysis_internal::solve(n, std::move(out_degree), que, for_each_pred);
}
