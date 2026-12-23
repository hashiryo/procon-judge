#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "pj.hpp"
// 比較用。入次数 0 の頂点を順に削る (Kahn)。全部削れれば閉路は無い。残った頂点はどれも残った頂点から入る辺を持つので、その辺を逆にたどると閉路に着く。
// 深さ優先の lib-neo は次の頂点の読み出しが前の読み出しを待つが、こちらは待ち行列の先の頂点を prefetch できる。
struct Solver {
  int n;
  std::vector<std::pair<int, int>> es;
  std::vector<int> cyc;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_), es(u.size()) {
    for (std::size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }

  void run() {
    struct Node {
      int start, indeg;
    };
    cyc.clear();
    const int m = int(es.size());
    std::vector<Node> node(n + 1, Node{0, 0});
    std::vector<int> to(m), q(n);
    for (const auto &[a, b] : es) ++node[a].start, ++node[b].indeg;
    for (int v = 1; v <= n; ++v) node[v].start += node[v - 1].start;
    for (int i = m; i--;) to[--node[es[i].first].start] = es[i].second;
    int tail = 0;
    for (int v = 0; v < n; ++v)
      if (!node[v].indeg) q[tail++] = v;
    for (int head = 0; head < tail; ++head) {
      if (head + 12 < tail) __builtin_prefetch(&node[q[head + 12]]);
      if (head + 8 < tail) __builtin_prefetch(to.data() + node[q[head + 8]].start);
      if (head + 4 < tail) {
        const int w = q[head + 4];
        for (int j = node[w].start, r = std::min(node[w + 1].start, j + 8); j < r; ++j) __builtin_prefetch(&node[to[j]], 1);
      }
      const int v = q[head];
      for (int j = node[v].start, r = node[v + 1].start; j < r; ++j) {
        const int x = to[j];
        if (--node[x].indeg == 0) q[tail++] = x;
      }
    }
    if (tail == n) return;
    // 残った頂点ごとに、残った頂点から入る辺を 1 本覚える。
    struct Pred {
      int v, e;
    };
    std::vector<Pred> pred(n);
    int cur = -1;
    for (int i = 0; i < m; ++i) {
      const auto [a, b] = es[i];
      if (node[a].indeg > 0 && node[b].indeg > 0) pred[b] = {a, i}, cur = b;
    }
    std::vector<int> path, used;
    while (pred[cur].v >= 0) {
      path.push_back(cur), used.push_back(pred[cur].e);
      const int p = pred[cur].v;
      pred[cur].v = -1, cur = p;
    }
    // path は辺を逆にたどった順なので、閉路の部分を後ろから並べる。
    int k = int(path.size()) - 1;
    while (path[k] != cur) --k;
    for (int i = int(path.size()) - 1; i > k; --i) cyc.push_back(used[i]);
    cyc.push_back(used[k]);
  }

  const std::vector<int> &cycle() const { return cyc; }
};
