#pragma once
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
// 巻き戻せるポテンシャル付き Union-Find。経路圧縮はせず、合併は大きさで寄せる。undo_pot_stack.hpp と違い、
// 履歴に積むのは {子, 合併前の p[子]} の 2 語だけ。合併前の w[子] は積まない。戻したあと根に戻った頂点の w は
// 合併したときの値のまま残るが、根の w を読む所が無い (find は p[x] >= 0 の頂点の w だけを読み、合併では
// 子にする根の w に書くだけ) ので、戻さなくてよい。覆う unite の回数も数えず、戻す先は time() が返す積んだ数で指す。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける。
// unite(u, v, w) は g(u) = g(v) * w を課す。戻り値は 0 = 合併した、1 = 同じ成分で成り立っていた、2 = 矛盾した。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> class UndoPotLean {
 using T= typename G::T;
 std::vector<int> p;
 std::vector<T> w;
 std::vector<std::pair<int, int>> his;
 T e= G::ti();

 public:
 explicit UndoPotLean(int n): p(n, -1), w(n, G::ti()) { his.reserve(n); }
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
  T pu, pv;
  int a= find(u, pu), b= find(v, pv);
  T d= G::op(G::op(pv, wuv), G::inv(pu));
  if(a == b) return d == e ? 1 : 2;
  if(p[a] < p[b]) std::swap(a, b), d= G::inv(d);
  his.push_back({a, p[a]});
  p[b]+= p[a], p[a]= b, w[a]= std::move(d);
  return 0;
 }
 int time() const { return (int)his.size(); }
 void rollback(int t) {
  assert(0 <= t), assert(t <= (int)his.size());
  while((int)his.size() > t) {
   const auto [v, pv]= his.back();
   his.pop_back();
   p[p[v]]-= pv, p[v]= pv;
  }
 }
};
}
