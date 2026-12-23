#pragma once
#include <utility>
#include <vector>
#include "pj.hpp"
// 比較用。次数 1 の葉を順に削る。隣接は作らず、頂点ごとに次数と隣の XOR だけを持てば、葉の相手が分かる。残りが空なら閉路は無い。
// 残った頂点はどれも 2 本以上の辺を持つので、頂点ごとに 2 本だけ覚え、来た辺と違う方へ進むと閉路に着く。
struct Solver {
  int n;
  std::vector<std::pair<int, int>> es;
  std::vector<int> vs, ids;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_), es(u.size()) {
    for (std::size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }

  void run() {
    struct Node {
      int deg, nb;
    };
    vs.clear(), ids.clear();
    std::vector<Node> node(n, Node{0, 0});
    std::vector<int> q(n);
    for (const auto &[a, b] : es) {
      ++node[a].deg, node[a].nb ^= b;
      ++node[b].deg, node[b].nb ^= a;
    }
    int tail = 0;
    for (int v = 0; v < n; ++v)
      if (node[v].deg == 1) q[tail++] = v;
    for (int head = 0; head < tail; ++head) {
      if (head + 8 < tail) __builtin_prefetch(&node[q[head + 8]], 1);
      if (head + 4 < tail) __builtin_prefetch(&node[node[q[head + 4]].nb], 1);
      const int v = q[head];
      if (node[v].deg != 1) continue;  // 相手が先に削られて孤立した
      const int x = node[v].nb;
      node[v].deg = 0, --node[x].deg, node[x].nb ^= v;
      if (node[x].deg == 1) q[tail++] = x;
    }
    int cur = 0;
    while (cur < n && node[cur].deg == 0) ++cur;
    if (cur == n) return;
    struct Slot {
      int e0, w0, e1, w1;
    };
    std::vector<Slot> slot(n, Slot{-1, -1, -1, -1});
    auto add = [&](int v, int i, int w) {
      Slot &s = slot[v];
      if (s.e0 < 0) s.e0 = i, s.w0 = w;
      else if (s.e1 < 0) s.e1 = i, s.w1 = w;
    };
    const int m = int(es.size());
    for (int i = 0; i < m; ++i) {
      const auto [a, b] = es[i];
      if (node[a].deg > 0 && node[b].deg > 0) add(a, i, b), add(b, i, a);
    }
    // 通った頂点は w0 を -1 にする。自己ループは 2 本とも同じ辺になり、すぐ同じ頂点に戻る。
    std::vector<int> path, used;
    int from = -1;
    while (slot[cur].w0 >= 0) {
      const Slot s = slot[cur];
      slot[cur].w0 = -1;
      const bool second = s.e0 == from;
      from = second ? s.e1 : s.e0;
      path.push_back(cur), used.push_back(from);
      cur = second ? s.w1 : s.w0;
    }
    int k = int(path.size()) - 1;
    while (path[k] != cur) --k;
    vs.assign(path.begin() + k, path.end());
    ids.assign(used.begin() + k, used.end());
  }

  const std::vector<int> &vertex() const { return vs; }
  const std::vector<int> &edge() const { return ids; }
};
