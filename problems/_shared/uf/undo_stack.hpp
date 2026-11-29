#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <vector>
// 巻き戻せる Union-Find。経路圧縮はせず、合併は大きさで寄せる。今の Library の UnionFind_Undoable と同じ形。
// 履歴は合併のたびに {子, 合併前の p[子], その記録が覆う unite の回数} を積む。合併しなかった unite は
// 最後の記録の回数だけ増やす。time() の値へ rollback(t) で戻せる。undo() は unite 1 回分だけ戻す。
// 根は p[x] < 0 で、その絶対値が大きさ。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
class UndoUFStack {
 std::vector<int> p;
 std::vector<std::array<int, 3>> his;
 int cur= 0;

 public:
 explicit UndoUFStack(int n): p(n, -1) {
  his.reserve(n + 1);
  his.push_back({-1, -1, 1});
 }
 int root(int x) const {
  while(p[x] >= 0) x= p[x];
  return x;
 }
 int size(int x) const { return -p[root(x)]; }
 // 繋いだら 1、繋がっていたら 0。
 int unite(int u, int v) {
  ++cur;
  u= root(u), v= root(v);
  if(u == v) {
   ++his.back()[2];
   return 0;
  }
  if(p[u] > p[v]) std::swap(u, v);
  his.push_back({v, p[v], 1});
  p[u]+= p[v], p[v]= u;
  return 1;
 }
 int time() const { return cur; }
 void undo() {
  assert(cur > 0);
  if(--cur; --his.back()[2] == 0) {
   const auto [v, pv, cnt]= his.back();
   his.pop_back();
   p[p[v]]-= pv, p[v]= pv;
  }
 }
 void rollback(int t) {
  assert(0 <= t), assert(t <= cur);
  if(t == cur) return;
  for(;;) {
   auto &[v, pv, cnt]= his.back();
   if((cur-= cnt) < t) {
    cnt= t - cur, cur= t;
    break;
   }
   p[p[v]]-= pv, p[v]= pv;
   his.pop_back();
  }
 }
};
}
