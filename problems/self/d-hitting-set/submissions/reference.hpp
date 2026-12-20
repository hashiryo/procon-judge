#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な d^k 分枝。
// 還元はしない。残った辺のうち最初の辺を 1 本選び、その辺の頂点を 1 つ取る分枝を順に試して、大きさ k 以下の
// hitting set を探す。大きさ 1 の辺は分枝の候補が 1 つだけになるので、そのまま取られる。
// 辺を取ると、その頂点を含む辺が消える。消した辺は取り消しの記録で戻す。
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <vector>

namespace hitting_set_reference {
struct Solver {
  int n, k, edges;
  std::vector<int> off, len, vals;
  std::vector<int> vstart, vinc;
  std::vector<char> alive;
  std::vector<int> alist, apos;
  std::vector<int> chosen, log;
  Solver(int n_, std::vector<int>&& off_, std::vector<int>&& len_, std::vector<int>&& vals_, std::vector<int>&& vstart_, std::vector<int>&& vinc_, int k_)
      : n(n_), k(k_), off(std::move(off_)), len(std::move(len_)), vals(std::move(vals_)), vstart(std::move(vstart_)), vinc(std::move(vinc_)) {
    edges = (int)len.size();
    alive.assign(edges, 1);
    apos.resize(edges);
    alist.reserve(edges);
    for (int e = 0; e < edges; ++e) {
      apos[e] = (int)alist.size();
      alist.push_back(e);
    }
  }
  void remove_edge(int e) {
    const int p = apos[e], last = alist.back();
    alist[p] = last;
    apos[last] = p;
    alist.pop_back();
    alive[e] = 0;
  }
  void add_edge(int e) {
    apos[e] = (int)alist.size();
    alist.push_back(e);
    alive[e] = 1;
  }
  bool dfs(int budget) {
    if (alist.empty()) return true;
    if (budget == 0) return false;
    const int e = alist.back();
    const int s = len[e];
    const int base = off[e];
    int buf[16];
    std::vector<int> vbuf;
    const int* vs = buf;
    if (s <= 16) {
      for (int i = 0; i < s; ++i) buf[i] = vals[base + i];
    } else {
      vbuf.assign(vals.begin() + base, vals.begin() + base + s);
      vs = vbuf.data();
    }
    for (int i = 0; i < s; ++i) {
      const int v = vs[i];
      const std::size_t logsz = log.size();
      chosen.push_back(v);
      for (int j = vstart[v], je = vstart[v + 1]; j < je; ++j) {
        const int f = vinc[j];
        if (alive[f]) {
          remove_edge(f);
          log.push_back(f);
        }
      }
      if (dfs(budget - 1)) return true;
      while (log.size() > logsz) {
        const int f = log.back();
        log.pop_back();
        add_edge(f);
      }
      chosen.pop_back();
    }
    return false;
  }
  std::optional<std::vector<int>> run() {
    if (k < 0) return std::nullopt;
    if (edges == 0) return std::vector<int>{};
    if (dfs(k)) return chosen;
    return std::nullopt;
  }
};
}  // namespace hitting_set_reference

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::vector<int>> &sets, int k) {
  assert(n >= 0);
  std::vector<int> off{0}, len, vals, tmp;
  bool has_empty = false;
  for (const auto &s : sets) {
    tmp.clear();
    for (int v : s) {
      assert(0 <= v && v < n);
      tmp.push_back(v);
    }
    std::sort(tmp.begin(), tmp.end());
    tmp.erase(std::unique(tmp.begin(), tmp.end()), tmp.end());
    if (tmp.empty()) has_empty = true;
    vals.insert(vals.end(), tmp.begin(), tmp.end());
    off.push_back((int)vals.size());
    len.push_back((int)tmp.size());
  }
  if (k < 0 || has_empty) return std::nullopt;
  const int edges = (int)len.size();
  if (edges == 0) return std::vector<int>{};
  std::vector<int> deg(n, 0);
  for (int v : vals) ++deg[v];
  std::vector<int> vstart(n + 1, 0);
  for (int v = 0; v < n; ++v) vstart[v + 1] = vstart[v] + deg[v];
  std::vector<int> vinc(vals.size());
  {
    std::vector<int> cur(vstart.begin(), vstart.begin() + n);
    for (int e = 0; e < edges; ++e)
      for (int j = off[e], je = j + len[e]; j < je; ++j) vinc[cur[vals[j]]++] = e;
  }
  hitting_set_reference::Solver solver(n, std::move(off), std::move(len), std::move(vals), std::move(vstart), std::move(vinc), k);
  return solver.run();
}
