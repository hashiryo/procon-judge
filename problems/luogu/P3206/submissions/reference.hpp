#pragma once
// 期待出力を作る参照実装。洛谷 P3206 ([HNOI2010]) の全動的最小全域森。ライブラリを使わない。
// 通知のたびに変わる重みを、道ごとの「版」に分ける。道 i の版は、その重みが効いている通知の区間 [birth, death)
// を持ち、通知 t のあとの答えには birth <= t < death の版が生きている。版の列を操作の時間の分割統治 (CDQ) で解く。
// ノードごとに、区間の中で消えも足されもしない版 (残る版) の最小全域森 T0 を作って入らない版を捨て、区間の中で
// 変わる版をすべて重み -∞ として先に union してから T0 を重みの順に見て、選ばれた版を縮約する。縮約したあとの
// 小さいグラフを子に渡し、幅が 1 になったら Kruskal で答えを出す。再帰の深さは log q。
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  struct Edge {
    int u, v;  // 縮約したあとの頂点番号
    long long w;
    int b, d;  // 生きている通知の区間 [b, d)
    int id;    // 版の番号 (重みが同じときの順を決める)
  };
  int n;
  std::vector<std::array<long long, 3>> init;
  std::vector<long long> ans;

  explicit Solver(int n_, const std::vector<std::array<long long, 3>>& es) : n(n_), init(es) {}

  static int root(std::vector<int>& p, int x) {
    while (p[x] >= 0) {
      if (p[p[x]] >= 0) p[x] = p[p[x]];
      x = p[x];
    }
    return x;
  }
  static bool merge(std::vector<int>& p, int a, int b) {
    a = root(p, a), b = root(p, b);
    if (a == b) return false;
    if (p[a] > p[b]) std::swap(a, b);
    p[a] += p[b], p[b] = a;
    return true;
  }

  void divide(int l, int r, std::vector<Edge> es, int vn, long long base) {
    // この区間で生きている通知がある版だけにする。
    {
      std::size_t k = 0;
      for (const Edge& e : es)
        if (e.b < e.d && e.b <= r - 1 && e.d > l) es[k++] = e;
      es.resize(k);
    }
    if (es.empty()) {
      for (int t = l; t < r; ++t) ans.push_back(base);
      return;
    }
    if (r - l == 1) {
      std::vector<int> p(std::size_t(vn), -1);
      long long s = base;
      for (const Edge& e : es)
        if (e.b <= l && l < e.d && merge(p, e.u, e.v)) s += e.w;
      ans.push_back(s);
      return;
    }
    const int mid = (l + r) / 2;
    // 残る版 (区間の中で消えも足されもしない版) の最小全域森 T0。es は重みの順に並んでいる。
    std::vector<char> perm(es.size(), 0);
    std::vector<int> t0;
    {
      std::vector<int> p(std::size_t(vn), -1);
      for (std::size_t i = 0; i < es.size(); ++i) {
        perm[i] = (es[i].b <= l && r <= es[i].d);
        if (perm[i] && merge(p, es[i].u, es[i].v)) t0.push_back(int(i));
      }
    }
    // 変わる版をすべて重み -∞ として先に union し、T0 を重みの順に見る。
    std::vector<int> p(std::size_t(vn), -1);
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) merge(p, es[i].u, es[i].v);
    std::vector<char> forced(es.size(), 0);
    std::vector<int> unforced;
    for (const int i : t0) {
      if (merge(p, es[i].u, es[i].v)) forced[i] = 1;
      else unforced.push_back(i);
    }
    // 縮約して、変わる版の端点の成分だけを子のグラフの頂点にする。
    std::vector<int> q(std::size_t(vn), -1);
    long long next_base = base;
    for (std::size_t i = 0; i < es.size(); ++i)
      if (forced[i]) merge(q, es[i].u, es[i].v), next_base += es[i].w;
    std::vector<int> verts;
    verts.reserve(es.size() + es.size());
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) verts.push_back(root(q, es[i].u)), verts.push_back(root(q, es[i].v));
    std::sort(verts.begin(), verts.end());
    verts.erase(std::unique(verts.begin(), verts.end()), verts.end());
    const int vn2 = int(verts.size());
    auto at = [&](int v) {
      const int c = root(q, v);
      return int(std::lower_bound(verts.begin(), verts.end(), c) - verts.begin());
    };
    std::vector<Edge> es2;
    es2.reserve(es.size());
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) es2.push_back({at(es[i].u), at(es[i].v), es[i].w, es[i].b, es[i].d, es[i].id});
    for (const int i : unforced) {
      const int a = at(es[i].u), b = at(es[i].v);
      if (a != b) es2.push_back({a, b, es[i].w, es[i].b, es[i].d, es[i].id});
    }
    std::sort(es2.begin(), es2.end(), [](const Edge& x, const Edge& y) { return x.w != y.w ? x.w < y.w : x.id < y.id; });
    divide(l, mid, es2, vn2, next_base);
    divide(mid, r, std::move(es2), vn2, next_base);
  }

  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    const int m = int(init.size()), q = int(ops.size());
    // 道ごとに版の列を作る。版の区間は通知の番号で [b, d)。
    std::vector<long long> cur(m);
    std::vector<int> begin(m, 0);
    for (int i = 0; i < m; ++i) cur[i] = init[i][2];
    std::vector<Edge> es;
    es.reserve(std::size_t(m) + std::size_t(q));
    int next_id = 0;
    for (int t = 0; t < q; ++t) {
      const int k = int(ops[t][0]);
      es.push_back({int(init[k][0]), int(init[k][1]), cur[k], begin[k], t, next_id++});
      cur[k] = ops[t][1], begin[k] = t;
    }
    for (int i = 0; i < m; ++i) es.push_back({int(init[i][0]), int(init[i][1]), cur[i], begin[i], q, next_id++});
    std::sort(es.begin(), es.end(), [](const Edge& x, const Edge& y) { return x.w != y.w ? x.w < y.w : x.id < y.id; });
    ans.clear();
    if (q > 0) divide(0, q, std::move(es), n, 0);
    return ans;
  }
};
