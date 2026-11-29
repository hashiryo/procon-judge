#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <vector>
// 巻き戻せる Union-Find。経路圧縮はせず、合併は大きさで寄せる。undo_stack.hpp と違い、積むのは
// {子, 合併前の p[子]} の 2 語だけで、合併を覆う unite の回数は数えない。戻す先は time() が返す
// 積んだ数で指す (unite 1 回分の undo() は持たない)。合併前の親の大きさは、親の今の値から
// 引いて戻すので積まない。根は p[x] < 0 で、その絶対値が大きさ。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
class UndoUFLean {
 std::vector<int> p;
 std::vector<std::array<int, 2>> his;

 public:
 explicit UndoUFLean(int n): p(n, -1) { his.reserve(n); }
 int root(int x) const {
  while(p[x] >= 0) x= p[x];
  return x;
 }
 int size(int x) const { return -p[root(x)]; }
 // 繋いだら 1、繋がっていたら 0。
 int unite(int u, int v) {
  u= root(u), v= root(v);
  if(u == v) return 0;
  if(p[u] > p[v]) std::swap(u, v);
  his.push_back({v, p[v]});
  p[u]+= p[v], p[v]= u;
  return 1;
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
