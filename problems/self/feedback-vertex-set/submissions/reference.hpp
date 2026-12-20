#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝。
// 次数 0 と 1 の頂点を外し、残ったグラフからサイクルを 1 つ見つけ、そのサイクルの頂点ごとに「その頂点を集合に入れて
// グラフから除く」分枝をたどる。次数 2 の頂点の縮約や三角形の 2 分枝はしない。頂点を除いたら次数 0 と 1 の頂点を外し直す。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace fvs_reference {
struct Solver {
  int n, alive_edges = 0;
  std::vector<int> eu, ev;
  std::vector<std::vector<int>> inc;
  std::vector<char> ealive, valive;
  std::vector<int> deg;
  std::vector<int> actives, apos;
  struct Op {
    int type, a;  // 0: remove edge a, 1: deactivate vertex a
  };
  std::vector<Op> log;
  std::vector<int> chosen;
  std::vector<int> mark, par, itidx, instack, stk;
  int stamp = 0;

  int other(int e, int v) const { return eu[e] == v ? ev[e] : eu[e]; }
  void delete_vertex(int v) {
    for (const int e : inc[v]) {
      if (!ealive[e]) continue;
      ealive[e] = 0;
      --alive_edges;
      --deg[eu[e]];
      --deg[ev[e]];
      log.push_back({0, e});
    }
    valive[v] = 0;
    const int p = apos[v], last = actives.back();
    actives[p] = last;
    apos[last] = p;
    actives.pop_back();
    log.push_back({1, v});
  }
  void undo(std::size_t to) {
    while (log.size() > to) {
      const Op op = log.back();
      log.pop_back();
      if (op.type == 0) {
        const int e = op.a;
        ealive[e] = 1;
        ++alive_edges;
        ++deg[eu[e]];
        ++deg[ev[e]];
      } else {
        const int v = op.a;
        valive[v] = 1;
        apos[v] = (int)actives.size();
        actives.push_back(v);
      }
    }
  }
  // start を含む成分を再帰を使わない DFS でたどり、最初に見つかった後ろ向き辺からサイクルを作る。
  std::vector<int> find_cycle(int start) {
    ++stamp;
    stk.clear();
    stk.push_back(start);
    mark[start] = stamp, par[start] = -1, itidx[start] = 0, instack[start] = stamp;
    while (!stk.empty()) {
      const int x = stk.back();
      if (itidx[x] == (int)inc[x].size()) {
        instack[x] = 0;
        stk.pop_back();
        continue;
      }
      const int e = inc[x][itidx[x]++];
      if (!ealive[e]) continue;
      const int y = other(e, x);
      if (y == par[x]) continue;
      if (mark[y] == stamp) {
        if (instack[y] == stamp) {
          std::vector<int> cyc;
          for (int z = x; z != y; z = par[z]) cyc.push_back(z);
          cyc.push_back(y);
          return cyc;
        }
        continue;
      }
      mark[y] = stamp, par[y] = x, itidx[y] = 0, instack[y] = stamp;
      stk.push_back(y);
    }
    return {};
  }
  bool dfs(int budget, std::vector<int> q) {
    const std::size_t log0 = log.size();
    std::size_t head = 0;
    while (head < q.size()) {
      const int v = q[head++];
      if (!valive[v] || deg[v] > 1) continue;
      std::vector<int> nb;
      nb.reserve((std::size_t)deg[v]);
      for (const int e : inc[v])
        if (ealive[e]) nb.push_back(other(e, v));
      delete_vertex(v);
      for (const int w : nb)
        if (valive[w]) q.push_back(w);
    }
    if (actives.empty()) return true;
    if (budget == 0) {
      undo(log0);
      return false;
    }
    std::vector<int> cyc = find_cycle(actives[0]);
    for (const int pick : cyc) {
      const std::size_t logb = log.size();
      chosen.push_back(pick);
      std::vector<int> nb;
      nb.reserve(inc[pick].size());
      for (const int e : inc[pick])
        if (ealive[e]) nb.push_back(other(e, pick));
      delete_vertex(pick);
      if (dfs(budget - 1, std::move(nb))) return true;
      chosen.pop_back();
      undo(logb);
    }
    undo(log0);
    return false;
  }
  std::optional<std::vector<int>> run(int k) {
    mark.assign(n, 0), par.assign(n, -1), itidx.assign(n, 0), instack.assign(n, 0);
    std::vector<int> q;
    for (int v = 0; v < n; ++v)
      if (deg[v] <= 1) q.push_back(v);
    if (dfs(k, std::move(q))) return chosen;
    return std::nullopt;
  }
};
}  // namespace fvs_reference

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  assert(n >= 0);
  std::vector<std::uint64_t> keys;
  keys.reserve(es.size());
  for (const auto &e : es) {
    int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    if (u > v) std::swap(u, v);
    keys.push_back(((std::uint64_t)(std::uint32_t)u << 32) | (std::uint64_t)(std::uint32_t)v);
  }
  if (k < 0) return std::nullopt;
  if (keys.empty()) return std::vector<int>{};
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  const int m = (int)keys.size();
  fvs_reference::Solver s;
  s.n = n;
  s.eu.resize(m), s.ev.resize(m), s.ealive.assign(m, 1), s.valive.assign(n, 1), s.deg.assign(n, 0);
  s.inc.assign(n, {});
  s.actives.resize(n), s.apos.resize(n);
  for (int v = 0; v < n; ++v) s.actives[v] = v, s.apos[v] = v;
  for (int e = 0; e < m; ++e) {
    const int u = (int)(keys[e] >> 32), v = (int)(keys[e] & 0xffffffffULL);
    s.eu[e] = u, s.ev[e] = v;
    s.inc[u].push_back(e), s.inc[v].push_back(e);
    ++s.deg[u], ++s.deg[v];
  }
  s.alive_edges = m;
  return s.run(k);
}
