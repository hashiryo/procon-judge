#pragma once
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
// 巻き戻せるポテンシャル付き Union-Find。経路圧縮はせず、合併は大きさで寄せる。今の Library の
// UnionFind_Potentialized_Undoable と同じ形で、履歴に {子, 合併前の p[子], 合併前の w[子], 覆う unite の回数}
// を積む。合併しなかった unite は回数だけ増やす。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける。
// 各頂点 x に群の元 g(x) を割り当て、unite(u, v, w) は g(u) = g(v) * w を課す。
// 戻り値は 0 = 合併した、1 = 同じ成分で成り立っていた、2 = 矛盾した。
// find(x, acc) は根を返し、acc に g(root)^-1 * g(x) を入れる。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> class UndoPotStack {
 using T= typename G::T;
 struct Rec {
  int v, pv;
  T wv;
  int cnt;
 };
 std::vector<int> p;
 std::vector<T> w;
 std::vector<Rec> his;
 int cur= 0;
 T e= G::ti();

 public:
 explicit UndoPotStack(int n): p(n, -1), w(n, G::ti()) {
  his.reserve(n + 1);
  his.push_back({-1, -1, G::ti(), 1});
 }
 int root(int x) const {
  while(p[x] >= 0) x= p[x];
  return x;
 }
 int find(int x, T& acc) const {
  if(p[x] < 0) {
   acc= e;
   return x;
  }
  acc= w[x];
  for(x= p[x]; p[x] >= 0; x= p[x]) acc= G::op(w[x], acc);
  return x;
 }
 // g(root)^-1 * g(x)
 T potential(int x) const {
  T acc;
  find(x, acc);
  return acc;
 }

 // g(u) = g(v) * wuv
 int unite(int u, int v, const T& wuv) {
  ++cur;
  T pu, pv;
  int a= find(u, pu), b= find(v, pv);
  T d= G::op(G::op(pv, wuv), G::inv(pu));
  if(a == b) {
   ++his.back().cnt;
   return d == e ? 1 : 2;
  }
  if(p[a] < p[b]) std::swap(a, b), d= G::inv(d);
  his.push_back({a, p[a], w[a], 1});
  p[b]+= p[a], p[a]= b, w[a]= std::move(d);
  return 0;
 }
 int time() const { return cur; }
 void undo() {
  assert(cur > 0);
  if(--cur; --his.back().cnt == 0) {
   const auto [v, pv, wv, cnt]= his.back();
   his.pop_back();
   p[p[v]]-= pv, p[v]= pv, w[v]= wv;
  }
 }
 void rollback(int t) {
  assert(0 <= t), assert(t <= cur);
  if(t == cur) return;
  for(;;) {
   auto& [v, pv, wv, cnt]= his.back();
   if((cur-= cnt) < t) {
    cnt= t - cur, cur= t;
    break;
   }
   p[p[v]]-= pv, p[v]= pv, w[v]= wv;
   his.pop_back();
  }
 }
};
}
