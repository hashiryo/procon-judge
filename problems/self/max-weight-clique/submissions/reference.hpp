#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝限定。
// 候補を重みの大きい順に並べ、貪欲彩色して色クラスに分ける。色クラスの先頭の頂点がそのクラスの最大の
// 重みなので、色 1 から c までのクラスの最大の重みの和が、候補のクリークの重みの上界になる。
// 色の大きいクラスから分枝し、今の重みと残りの色クラスの最大の重みの和が最良を超えない枝を切る。
// 候補は頂点の列で持ち、隣接は 64 bit 語のビット列で持つ。節ごとに候補を並べ替え、子の列を作る。
// 最初の最良は、重みのいちばん大きい候補から、候補との隣接を保ちながら重みのいちばん大きい候補を
// 足していく貪欲クリーク。
#include <algorithm>
#include <array>
#include <vector>

namespace max_weight_clique_reference {
using u64 = unsigned long long;
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, const std::vector<long long> &w) {
  if (n == 0) return {};
  const int W = (n + 63) >> 6;
  std::vector<u64> rows((size_t)n * W, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (u == v) continue;
    rows[(size_t)u * W + (v >> 6)] |= 1ULL << (v & 63);
    rows[(size_t)v * W + (u >> 6)] |= 1ULL << (u & 63);
  }
  auto linked = [&](int u, int v) { return (rows[(size_t)u * W + (v >> 6)] >> (v & 63)) & 1ULL; };
  auto by_weight = [&](int a, int b) { return w[a] != w[b] ? w[a] > w[b] : a < b; };
  long long best = 0;
  std::vector<int> best_v, cur;
  auto expand = [&](auto &&self, const std::vector<int> &in, long long cur_w) -> void {
    std::vector<int> cand = in;
    std::sort(cand.begin(), cand.end(), by_weight);
    const int m = (int)cand.size();
    if (m == 0) return;
    // 重みの大きい順に貪欲彩色する。クラスの最初の頂点がそのクラスの最大の重み。
    std::vector<std::vector<int>> cls;
    for (int i = 0; i < m; ++i) {
      const int v = cand[i];
      int c = 0;
      for (;; ++c) {
        if (c == (int)cls.size()) {
          cls.emplace_back();
          break;
        }
        bool ok = true;
        for (const int u : cls[c])
          if (linked(v, u)) {
            ok = false;
            break;
          }
        if (ok) break;
      }
      cls[c].push_back(v);
    }
    const int k = (int)cls.size();
    // 色クラスの順に並べ、クラスの中は重みの小さい順にする (後ろからたどると重い頂点から試す)。
    std::vector<int> ord;
    ord.reserve(m);
    std::vector<int> bounds(k + 1);
    std::vector<long long> cw(k + 1, 0);
    bounds[0] = 0;
    for (int c = 0; c < k; ++c) {
      for (int i = (int)cls[c].size() - 1; i >= 0; --i) ord.push_back(cls[c][i]);
      bounds[c + 1] = (int)ord.size();
      cw[c + 1] = cw[c] + w[cls[c][0]];
    }
    int c = k - 1;
    for (int i = m - 1; i >= 0; --i) {
      while (i < bounds[c]) --c;
      const int v = ord[i];
      if (cur_w + cw[c] + w[v] <= best) break;
      const long long nw = cur_w + w[v];
      cur.push_back(v);
      if (nw > best) best = nw, best_v = cur;
      std::vector<int> child;
      child.reserve(i);
      for (int j = 0; j < i; ++j)
        if (linked(v, ord[j])) child.push_back(ord[j]);
      if (!child.empty()) self(self, child, nw);
      cur.pop_back();
    }
  };
  std::vector<int> root;
  for (int v = 0; v < n; ++v)
    if (w[v] > 0) root.push_back(v);
  std::sort(root.begin(), root.end(), by_weight);
  {
    std::vector<int> cand = root, pick;
    long long sum = 0;
    while (!cand.empty()) {
      const int v = cand.front();
      pick.push_back(v);
      sum += w[v];
      std::vector<int> nxt;
      for (const int u : cand)
        if (u != v && linked(v, u)) nxt.push_back(u);
      cand.swap(nxt);
    }
    if (sum > best) best = sum, best_v = pick;
  }
  expand(expand, root, 0);
  return best_v;
}
}  // namespace max_weight_clique_reference

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, const std::vector<long long> &w) {
  return max_weight_clique_reference::solve(n, es, w);
}
