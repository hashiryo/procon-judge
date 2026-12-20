#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な 2^k 分枝。
// 次数 1 の頂点の還元だけを行い、残った辺を 1 本選んで両端のどちらかを選ぶ 2 分枝で、大きさ k 以下の
// 頂点被覆を探す。次数 > k の還元と Buss の kernel は使わない。
// 隣接は重複を落とした隣接リストで持ち、探索の状態は取り消しの記録で戻す。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <optional>
#include <vector>

namespace vertex_cover_reference {
enum RecType { REC_TAKE, REC_DEG_DEC, REC_ALIST_REM, REC_Q1_PUSH, REC_Q1_POP };
struct Rec {
  int type, a, b, c;
};
struct Solver {
  int n, k, edges;
  std::vector<std::vector<int>> adj;
  std::vector<int> deg;
  std::vector<char> alive;
  std::vector<int> alist, apos, q1, cover;
  std::vector<Rec> log;
  Solver(int n_, std::vector<std::vector<int>> a, int k_) : n(n_), k(k_), adj(std::move(a)) {
    deg.resize(n);
    edges = 0;
    for (int v = 0; v < n; ++v) deg[v] = int(adj[v].size()), edges += deg[v];
    edges /= 2;
    alive.assign(n, 1);
    apos.assign(n, -1);
    for (int v = 0; v < n; ++v)
      if (deg[v] >= 1) {
        apos[v] = int(alist.size());
        alist.push_back(v);
      }
    for (int v = 0; v < n; ++v)
      if (deg[v] == 1) q1.push_back(v);
  }
  void alist_remove(int v) {
    const int p = apos[v];
    const int last = alist.back();
    alist[p] = last;
    apos[last] = p;
    alist.pop_back();
    apos[v] = -1;
    log.push_back({REC_ALIST_REM, v, p, last == v ? -1 : last});
  }
  void take(int u) {
    cover.push_back(u);
    log.push_back({REC_TAKE, u, 0, 0});
    alive[u] = 0;
    edges -= deg[u];
    --k;
    alist_remove(u);
    for (int w : adj[u])
      if (alive[w]) {
        --deg[w];
        log.push_back({REC_DEG_DEC, w, 0, 0});
        if (deg[w] == 0) {
          alist_remove(w);
        } else if (deg[w] == 1) {
          q1.push_back(w);
          log.push_back({REC_Q1_PUSH, w, 0, 0});
        }
      }
  }
  void undo_to(std::size_t cp) {
    while (log.size() > cp) {
      const Rec r = log.back();
      log.pop_back();
      if (r.type == REC_TAKE) {
        alive[r.a] = 1;
        edges += deg[r.a];
        ++k;
        cover.pop_back();
      } else if (r.type == REC_DEG_DEC) {
        ++deg[r.a];
      } else if (r.type == REC_ALIST_REM) {
        const int v = r.a, p = r.b, last = r.c;
        if (last == -1) {
          alist.push_back(v);
          apos[v] = p;
        } else {
          alist.push_back(last);
          apos[last] = int(alist.size()) - 1;
          alist[p] = v;
          apos[v] = p;
        }
      } else if (r.type == REC_Q1_PUSH) {
        assert(q1.back() == r.a);
        q1.pop_back();
      } else {
        q1.push_back(r.a);
      }
    }
  }
  bool dfs() {
    const std::size_t saved = log.size();
    for (;;) {
      while (!q1.empty()) {
        const int v = q1.back();
        q1.pop_back();
        log.push_back({REC_Q1_POP, v, 0, 0});
        if (!alive[v] || deg[v] != 1) continue;
        int u = -1;
        for (int w : adj[v])
          if (alive[w]) {
            u = w;
            break;
          }
        take(u);
        if (k < 0) {
          undo_to(saved);
          return false;
        }
      }
      if (edges == 0) return true;
      if (k == 0) {
        undo_to(saved);
        return false;
      }
      break;
    }
    const int u = alist.back();
    int v = -1;
    for (int w : adj[u])
      if (alive[w]) {
        v = w;
        break;
      }
    const int bd[2] = {u, v};
    for (const int x : bd) {
      take(x);
      if (k >= 0 && dfs()) return true;
      undo_to(saved);
    }
    return false;
  }
  std::optional<std::vector<int>> run() {
    if (k < 0) return std::nullopt;
    if (edges == 0) return std::vector<int>{};
    if (dfs()) return cover;
    return std::nullopt;
  }
};
}  // namespace vertex_cover_reference

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  assert(n >= 0);
  std::vector<std::vector<int>> adj(n);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  for (int v = 0; v < n; ++v) {
    auto &a = adj[v];
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
  }
  vertex_cover_reference::Solver solver(n, std::move(adj), k);
  return solver.run();
}
