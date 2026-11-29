#pragma once
#include <algorithm>
#include <cassert>
#include <vector>
// 巻き戻せる Union-Find。経路圧縮はせず、合併は大きさで寄せる。親と大きさを別の配列に持ち、
// 履歴には合併で子にした根の番号だけを積む。戻すときは、親の大きさから子の大きさ (子の列に残っている)
// を引いて戻す。根は par[x] == x。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
class UndoUFPSize {
 std::vector<int> par, sz, his;

 public:
 explicit UndoUFPSize(int n): par(n), sz(n, 1) {
  for(int i= 0; i < n; ++i) par[i]= i;
  his.reserve(n);
 }
 int root(int x) const {
  while(par[x] != x) x= par[x];
  return x;
 }
 int size(int x) const { return sz[root(x)]; }
 // 繋いだら 1、繋がっていたら 0。
 int unite(int u, int v) {
  u= root(u), v= root(v);
  if(u == v) return 0;
  if(sz[u] < sz[v]) std::swap(u, v);
  sz[u]+= sz[v], par[v]= u;
  his.push_back(v);
  return 1;
 }
 int time() const { return (int)his.size(); }
 void rollback(int t) {
  assert(0 <= t), assert(t <= (int)his.size());
  while((int)his.size() > t) {
   const int v= his.back();
   his.pop_back();
   const int u= par[v];
   sz[u]-= sz[v], par[v]= v;
  }
 }
};
}
