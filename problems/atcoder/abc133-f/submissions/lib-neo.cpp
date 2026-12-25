// lib-patricia.cpp の木を NeoLibrary の HeavyLightDecomposition にしたもの。根からの道の色ごとの本数と長さの和は、
// NeoLibrary の永続セグメント木 (neo/base/ds/range/PersistentSegmentTree.hpp) で持つ。根から順に版を作るのは、
// HLD の位置の順 (親が子より前) に回す。色は、辺の色と問いの x をまとめて座標圧縮する。
#include <iostream>
#include <array>
#include <algorithm>
#include <vector>
#include "neo/base/ds/range/PersistentSegmentTree.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct CntSum {
 struct T {
  int c;
  long long s;
 };
 static T ti() { return {0, 0}; }
 static T op(T a, T b) { return {a.c + b.c, a.s + b.s}; }
};
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<array<int, 2>> es(N - 1);
 vector<int> c(N - 1), d(N - 1);
 for(int i= 0; i < N - 1; ++i) in >> es[i][0] >> es[i][1] >> c[i] >> d[i], --es[i][0], --es[i][1];
 vector<array<int, 4>> qs(Q);
 for(auto& q: qs) in >> q[0] >> q[1] >> q[2] >> q[3];
 vector<int> xs;
 xs.reserve(N + Q);
 for(int i= 0; i < N - 1; ++i) xs.push_back(c[i]);
 for(auto& q: qs) xs.push_back(q[0]);
 sort(xs.begin(), xs.end()), xs.erase(unique(xs.begin(), xs.end()), xs.end());
 const int m= (int)xs.size();
 auto idx= [&](int x) { return int(lower_bound(xs.begin(), xs.end(), x) - xs.begin()); };
 HeavyLightDecomposition hld(N, es, 0);
 vector<int> pe(N, -1);  // 頂点 -> 親への辺
 for(int i= 0; i < N - 1; ++i) pe[hld.parent(es[i][0]) == es[i][1] ? es[i][0] : es[i][1]]= i;
 using PST= PersistentSegmentTree<CntSum>;
 vector<PST> ps(N);
 ps[0]= PST(m);
 vector<int> dep(N);
 for(int i= 1; i < N; ++i) {
  const int u= hld.to_vertex(i), v= hld.parent(u), e= pe[u], k= idx(c[e]);
  const CntSum::T cur= ps[v].get(k);
  ps[u]= ps[v].set(k, {cur.c + 1, cur.s + d[e]});
  dep[u]= dep[v] + d[e];
 }
 for(auto& q: qs) {
  const int x= q[0], y= q[1], u= q[2] - 1, v= q[3] - 1;
  const int lca= hld.lca(u, v), k= idx(x);
  const bool has= k < m && xs[k] == x;
  auto get= [&](const PST& p) { return has ? p.get(k) : CntSum::T{0, 0}; };
  const CntSum::T a= get(ps[u]), b= get(ps[v]), l= get(ps[lca]);
  out << dep[u] + dep[v] - 2 * dep[lca] + y * (a.c + b.c - 2 * l.c) - (a.s + b.s - 2 * l.s) << '\n';
 }
 return 0;
}
