#pragma once
// 期待出力を作る参照実装。ライブラリを使わず、f(l) の単調性を使った分割統治と、戻せる偶奇つき union-find で解く。
// f(l) を「辺 l から除いていくと二部グラフになる最小の r (無ければ m + 1)」とすると、f は l について
// 単調に増える。l を区間 [l1, l2] に切り、f(l) が [r1, r2] に入ると分かっているとき、中点 mid の f を、
// 辺 [0, l1) と [r2, m) を載せた union-find に辺 [l1, mid) を足し、r を r2 から下げながら辺 r - 1 を
// 足していって求める。二部でなくなった 1 本を戻したときの r が f(mid)。左右に分けて再帰し、戻るときは
// rollback で足した辺を戻す。奇閉路の有無は、同じ色どうしを結ぶ辺が出たときに端点を目印の頂点につないで
// 覚える。再帰の深さは log m。
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  struct Dsu {
    std::vector<int> p;   // p[x] < 0 なら根で、絶対値が大きさ。そうでなければ親
    std::vector<char> c;  // 親との色の差
    std::vector<std::pair<int, int>> hist;  // 合併した {子, 合併前の p[子]}
    int marker;
    explicit Dsu(int n) : p(std::size_t(n) + 1, -1), c(std::size_t(n) + 1, 0), marker(n) {}
    int root(int x, int& col) const {
      col= 0;
      while(p[x] >= 0) col^= c[x], x= p[x];
      return x;
    }
    int find(int x) const {
      while(p[x] >= 0) x= p[x];
      return x;
    }
    int time() const { return (int)hist.size(); }
    void rollback(int t) {
      while((int)hist.size() > t) {
        const auto [v, pv]= hist.back();
        hist.pop_back();
        p[p[v]]-= pv, p[v]= pv;
      }
    }
    // u と v の色の差が want (0: 同じ、1: 違う) になるように課す。0: 合併した、1: 前から成り立っていた、2: 矛盾した。
    int unite(int u, int v, int want) {
      int cu, cv;
      int a= root(u, cu), b= root(v, cv);
      const int diff= cu ^ cv;
      if(a == b) return diff == want ? 1 : 2;
      if(p[a] > p[b]) std::swap(a, b), std::swap(cu, cv);
      hist.push_back({b, p[b]});
      p[a]+= p[b], p[b]= a;
      c[b]= char(want ^ diff);
      return 0;
    }
    void add(int u, int v) {
      if(unite(u, v, 1) == 2) unite(u, marker, 0);
    }
    bool bipartite() const { return -p[find(marker)] == 1; }
  };
  int n= 0, m= 0;
  std::vector<std::pair<int, int>> es;
  std::vector<int> f;
  explicit Solver(int n_) : n(n_) {}
  // 前提: dsu は辺 [0, l1) と [r2, m) を載せている。l1 <= l <= l2 の f(l) は [r1, r2] か m + 1。
  void solve(Dsu& dsu, int l1, int l2, int r1, int r2) {
    if(l1 > l2) return;
    const int t0= dsu.time();
    const int mid= (l1 + l2) / 2;
    for(int i= l1; i < mid; ++i) dsu.add(es[i].first, es[i].second);
    int r= r2;
    bool found= true;
    if(!dsu.bipartite()) {
      found= false;  // この l ではどの r でも二部にならない
    } else {
      while(r > r1) {
        const int t= dsu.time();
        dsu.add(es[r - 1].first, es[r - 1].second);
        if(!dsu.bipartite()) {
          dsu.rollback(t);
          break;
        }
        --r;
      }
    }
    f[mid]= found ? r : m + 1;
    dsu.rollback(t0);
    // 左: l in [l1, mid - 1]、f は [r1, rhi]。dsu の後ろを rhi からにする。
    const int rhi= found ? r : r2;
    for(int i= rhi; i < r2; ++i) dsu.add(es[i].first, es[i].second);
    solve(dsu, l1, mid - 1, r1, rhi);
    dsu.rollback(t0);
    // 右: l in [mid + 1, l2]、f は [f(mid), r2]。f(mid) が無ければ、右はすべて無し (単調)。
    if(found) {
      for(int i= l1; i <= mid; ++i) dsu.add(es[i].first, es[i].second);
      solve(dsu, mid + 1, l2, r, r2);
      dsu.rollback(t0);
    }
  }
  std::vector<char> run(const std::vector<std::pair<int, int>>& edges, const std::vector<std::pair<int, int>>& queries) {
    es= edges;
    m= (int)es.size();
    f.assign(std::size_t(m), m + 1);
    Dsu dsu(n);
    if(m > 0) solve(dsu, 0, m - 1, 0, m);
    std::vector<char> ans;
    ans.reserve(queries.size());
    for(const auto& q : queries) ans.push_back(f[q.first] > q.second + 1 ? 1 : 0);
    return ans;
  }
};
