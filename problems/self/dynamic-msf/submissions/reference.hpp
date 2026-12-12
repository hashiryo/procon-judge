#pragma once
// 期待出力を作る参照実装。ライブラリを使わず、操作の時間の分割統治 (CDQ) で解く。
// 辺ごとに、生まれた操作の次から消された操作までを生きている区間 [birth, death) とし、区間 [l, r) を再帰で半分に分ける。
// ノードごとに、区間の中で消えも足されもしない辺 (残る辺) の最小全域森 T0 を作って入らない辺を捨て、区間の中で
// 触られる辺をすべて重み -∞ として先に union してから T0 を重みの順に見て、選ばれた辺を縮約する。縮約したあとの
// 小さいグラフを子に渡す。幅が 1 になったら、そこで問いがあれば小さいグラフの Kruskal で答えを出す。
// ライブラリの平方分割と同じ縮約を使うが、分割の仕方も実装も別にしたもの。再帰の深さは log q。
#include <algorithm>
#include <array>
#include <cstddef>
#include <unordered_map>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  struct Edge {
    int u, v;  // 縮約したあとの頂点番号
    long long w;
    int birth, death;  // 生きている操作の区間 [birth, death)
    int id;            // もとの辺の番号 (重みが同じときの順を決める)
  };
  struct Op {
    int kind;  // 0: link, 1: cut, 2: query
    int id;
  };
  int n;
  std::vector<Edge> edges;
  std::vector<Op> ops;
  std::vector<long long> ans;

  explicit Solver(int n_) : n(n_) {}

  static int find(std::vector<int>& p, int x) {
    while (p[x] >= 0) {
      if (p[p[x]] >= 0) p[x] = p[p[x]];
      x = p[x];
    }
    return x;
  }
  static bool unite(std::vector<int>& p, int a, int b) {
    a = find(p, a), b = find(p, b);
    if (a == b) return false;
    if (p[a] > p[b]) std::swap(a, b);
    p[a] += p[b], p[b] = a;
    return true;
  }

  void solve(int l, int r, std::vector<Edge> es, int vn, long long base) {
    // この区間で生きている時点がある辺だけにする。
    {
      std::size_t k = 0;
      for (const Edge& e : es)
        if (e.birth < e.death && e.birth <= r - 1 && e.death > l) es[k++] = e;
      es.resize(k);
    }
    if (es.empty()) {
      for (int i = l; i < r; ++i)
        if (ops[i].kind == 2) ans.push_back(base);
      return;
    }
    if (r - l == 1) {
      if (ops[l].kind == 2) {
        std::vector<int> p(std::size_t(vn), -1);
        long long s = base;
        for (const Edge& e : es)
          if (e.birth <= l && l < e.death && unite(p, e.u, e.v)) s += e.w;
        ans.push_back(s);
      }
      return;
    }
    const int mid = (l + r) / 2;
    // 残る辺の最小全域森 T0。es は重みの順に並んでいる。
    std::vector<char> perm(es.size(), 0);
    std::vector<int> t0;
    {
      std::vector<int> p(std::size_t(vn), -1);
      for (std::size_t i = 0; i < es.size(); ++i) {
        perm[i] = (es[i].birth <= l && r <= es[i].death);
        if (perm[i] && unite(p, es[i].u, es[i].v)) t0.push_back(int(i));
      }
    }
    // 触られる辺をすべて重み -∞ として先に union し、T0 を重みの順に見る。
    std::vector<int> p(std::size_t(vn), -1);
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) unite(p, es[i].u, es[i].v);
    std::vector<char> forced(es.size(), 0);
    std::vector<int> unforced;
    for (const int i : t0) {
      if (unite(p, es[i].u, es[i].v)) forced[i] = 1;
      else unforced.push_back(i);
    }
    // 縮約して、触られる辺の端点の成分だけを子のグラフの頂点にする。
    std::vector<int> q(std::size_t(vn), -1);
    long long next_base = base;
    for (std::size_t i = 0; i < es.size(); ++i)
      if (forced[i]) unite(q, es[i].u, es[i].v), next_base += es[i].w;
    std::vector<int> verts;
    verts.reserve(es.size() + es.size());
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) verts.push_back(find(q, es[i].u)), verts.push_back(find(q, es[i].v));
    std::sort(verts.begin(), verts.end());
    verts.erase(std::unique(verts.begin(), verts.end()), verts.end());
    const int vn2 = int(verts.size());
    auto loc = [&](int v) {
      const int c = find(q, v);
      return int(std::lower_bound(verts.begin(), verts.end(), c) - verts.begin());
    };
    // 子に渡す辺。触られる辺と、縮約されなかった T0 の辺のうち、縮約したあとの両端が違う成分のもの。
    std::vector<Edge> es2;
    es2.reserve(es.size());
    for (std::size_t i = 0; i < es.size(); ++i)
      if (!perm[i]) es2.push_back({loc(es[i].u), loc(es[i].v), es[i].w, es[i].birth, es[i].death, es[i].id});
    for (const int i : unforced) {
      const int a = loc(es[i].u), b = loc(es[i].v);
      if (a != b) es2.push_back({a, b, es[i].w, es[i].birth, es[i].death, es[i].id});
    }
    std::sort(es2.begin(), es2.end(), [](const Edge& x, const Edge& y) { return x.w != y.w ? x.w < y.w : x.id < y.id; });
    solve(l, mid, es2, vn2, next_base);
    solve(mid, r, std::move(es2), vn2, next_base);
  }

  std::vector<long long> run(const std::vector<std::array<long long, 4>>& raw) {
    const int q = int(raw.size());
    ops.assign(std::size_t(q), Op{2, 0});
    std::vector<int> eu, ev, birth;
    std::vector<long long> ew;
    std::vector<int> death;
    std::unordered_map<long long, std::vector<int>> stk;
    stk.reserve(std::size_t(q) + 1);
    for (int i = 0; i < q; ++i) {
      const auto& e = raw[i];
      if (e[0] == 0) {
        const int id = int(ew.size());
        eu.push_back(int(e[1])), ev.push_back(int(e[2])), ew.push_back(e[3]);
        birth.push_back(i + 1), death.push_back(q);
        stk[std::min(e[1], e[2]) << 32 | std::max(e[1], e[2])].push_back(id);
        ops[i] = {0, id};
      } else if (e[0] == 1) {
        auto& s = stk[std::min(e[1], e[2]) << 32 | std::max(e[1], e[2])];
        const int id = s.back();
        s.pop_back();
        death[id] = i;
        ops[i] = {1, id};
      }
    }
    edges.clear();
    for (int id = 0; id < int(ew.size()); ++id) edges.push_back({eu[id], ev[id], ew[id], birth[id], death[id], id});
    std::sort(edges.begin(), edges.end(), [](const Edge& x, const Edge& y) { return x.w != y.w ? x.w < y.w : x.id < y.id; });
    ans.clear();
    if (q > 0) solve(0, q, edges, n, 0);
    return ans;
  }
};
