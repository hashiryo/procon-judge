#pragma once
// NeoLibrary の並列二分探索 (neo/base/engine/query/parallel_binary_search.hpp) と UnionFind
// (neo/base/ds/set/UnionFind.hpp)。辺を 0..m-1 の更新として、問い i は「u と v が連結」で判定する。
// 答えは、初めて連結になるまでに足した辺の数 t (0 <= t <= m)。t = m + 1 は m 本足しても連結でない。
#include <algorithm>
#include "pj.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/engine/query/parallel_binary_search.hpp"
struct Solver {
 int n, m, q;
 vector<pair<int, int>> edges, qs;
 vector<int> ans;
 UnionFind uf{0};
 explicit Solver(int n, const vector<pair<int, int>>& edges, const vector<pair<int, int>>& qs): n(n), m(edges.size()), q(qs.size()), edges(edges), qs(qs) {}
 void run() {
  uf= UnionFind(n);
  auto init= [&]() { std::fill(uf.p.begin(), uf.p.end(), -1); };
  auto upd= [&](int t) { uf.unite(edges[t].first, edges[t].second); };
  auto check= [&](int i) { return uf.same(qs[i].first, qs[i].second); };
  const vector<int> res= parallel_binary_search(q, 0, m + 1, init, upd, check);
  ans.resize(q);
  for(int i= 0; i < q; ++i) ans[i]= res[i] <= m ? res[i] : -1;
 }
 const vector<int>& answer() const { return ans; }
};
