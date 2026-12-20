#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝限定。
// 連結成分に分け、次数 0 と 1 の頂点を還元で取り除き、残った 1 つの成分では最大次数の頂点 v で
// 「v を解に入れる (N[v] を除く)」と「v を除く」の 2 つに分枝して、両方を解いて大きいほうを返す。
// 頂点の隣接はベクタで持ち、取り除いた頂点とその次数の変更は記録して分枝のあとに戻す。
// 解は頂点の番号の列で、選んだ順に並ぶ (昇順ではない)。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <deque>
#include <utility>
#include <vector>

namespace sparse_mis_reference {
struct Op {
 int type, a, b;
};
class Solver {
 std::vector<std::vector<int>> adj;
 std::vector<int> deg;
 std::vector<char> alive;
 std::vector<unsigned> visited_mark;
 unsigned stamp= 0;
 std::vector<Op> log;
 std::vector<int> selected;
 void next_stamp() {
  ++stamp;
  if(stamp == 0) {
   std::fill(visited_mark.begin(), visited_mark.end(), 0);
   stamp= 1;
  }
 }
 void del(int v) {
  for(int u: adj[v]) if(alive[u]) --deg[u];
  alive[v]= 0;
  log.push_back({0, v, 0});
 }
 void select(int v) {
  selected.push_back(v);
  log.push_back({1, 0, 0});
 }
 void rollback(std::size_t snap) {
  while(log.size() > snap) {
   const Op op= log.back();
   log.pop_back();
   if(op.type == 0) {
    const int v= op.a;
    alive[v]= 1;
    for(int u: adj[v]) if(alive[u]) ++deg[u];
   } else {
    selected.pop_back();
   }
  }
 }
 void reduce(const std::vector<int>& verts) {
  std::deque<int> q;
  for(int v: verts) if(alive[v]) q.push_back(v);
  while(!q.empty()) {
   const int v= q.front();
   q.pop_front();
   if(!alive[v]) continue;
   if(deg[v] == 0) {
    select(v);
    del(v);
    continue;
   }
   if(deg[v] == 1) {
    int u= -1;
    for(int x: adj[v]) if(alive[x]) { u= x; break; }
    assert(u >= 0);
    select(v);
    for(int x: adj[u]) if(alive[x] && x != v) q.push_back(x);
    del(v), del(u);
   }
  }
 }
 std::vector<int> solve(const std::vector<int>& verts) {
  const std::size_t snap= log.size();
  const std::size_t sel_base= selected.size();
  reduce(verts);
  std::vector<int> active;
  for(int v: verts) if(alive[v]) active.push_back(v);
  std::vector<int> child_sol;
  if(!active.empty()) {
   next_stamp();
   const unsigned vis= stamp;
   std::vector<std::vector<int>> all;
   for(int v: active) if(visited_mark[v] != vis) {
    std::vector<int> c;
    c.push_back(v);
    visited_mark[v]= vis;
    for(std::size_t i= 0; i < c.size(); ++i) {
     const int x= c[i];
     for(int u: adj[x]) if(alive[u] && visited_mark[u] != vis) {
      visited_mark[u]= vis;
      c.push_back(u);
     }
    }
    all.push_back(std::move(c));
   }
   if(all.size() == 1) {
    int bv= active[0];
    for(int v: active)
     if(deg[v] > deg[bv] || (deg[v] == deg[bv] && v < bv)) bv= v;
    const std::size_t sA= log.size();
    select(bv);
    for(int u: adj[bv]) if(alive[u]) del(u);
    del(bv);
    child_sol= solve(active);
    child_sol.push_back(bv);
    rollback(sA);
    const std::size_t sB= log.size();
    del(bv);
    auto solB= solve(active);
    rollback(sB);
    if(solB.size() > child_sol.size()) child_sol= std::move(solB);
   } else {
    for(auto& c: all) {
     auto s= solve(c);
     child_sol.insert(child_sol.end(), s.begin(), s.end());
    }
   }
  }
  std::vector<int> res;
  for(std::size_t i= sel_base; i < selected.size(); ++i) res.push_back(selected[i]);
  res.insert(res.end(), child_sol.begin(), child_sol.end());
  rollback(snap);
  return res;
 }
public:
 Solver(int n, const std::vector<std::pair<int, int>>& edges) {
  adj.resize(n);
  deg.assign(n, 0);
  alive.assign(n, 1);
  visited_mark.assign(n, 0);
  for(auto [u, v]: edges) {
   adj[u].push_back(v);
   adj[v].push_back(u);
   ++deg[u], ++deg[v];
  }
 }
 std::vector<int> run() {
  if(adj.empty()) return {};
  std::vector<int> all(adj.size());
  for(int i= 0; i < int(adj.size()); ++i) all[i]= i;
  return solve(all);
 }
};
}  // namespace sparse_mis_reference

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>>& es) {
 std::vector<std::pair<int, int>> edges;
 edges.reserve(es.size());
 for(const auto& e: es) {
  int a= e[0], b= e[1];
  assert(0 <= a && a < n && 0 <= b && b < n);
  if(a == b) continue;
  if(a < b) edges.push_back({a, b});
  else edges.push_back({b, a});
 }
 std::sort(edges.begin(), edges.end());
 edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
 if(n == 0) return {};
 sparse_mis_reference::Solver solver(n, edges);
 return solver.run();
}
