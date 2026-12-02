#pragma once
#include <utility>
#include <vector>
// 巻き戻せる、成分の和をもつ union-find (仮の名前)。合併を大きさの大きいほうに寄せ、経路圧縮はしないので
// find は O(log n)。根は p[x] < 0 で、その絶対値が大きさ。s[x] は、x が根なら成分の和、根でなければ使わない
// (合併したときに s[子] を書き換えないので、合併を戻すとそのまま成分の和に戻る)。
// 履歴は合併と加算を 1 本に積む。戻す先は time() が返す積んだ数で指し、rollback(t) は time() が t だった
// ときの状態に戻す。合併しなかった unite は履歴を積まない。加算は加算したときの根を積むので、戻すときに
// find をしない。積むのはどちらも 2 語で、合併 1 回か加算 1 回につき 1 増える。
class UndoableUnionFindSum {
 std::vector<int> p;
 std::vector<long long> s;
 struct Entry {
  int v;        // 合併: 子の頂点。加算: 加算したときの根。
  long long x;  // 合併: 合併前の p[v] (負の大きさ)。加算: 加算した値。
  bool merge;
 };
 std::vector<Entry> his;
 public:
 explicit UndoableUnionFindSum(int n= 0): p(n, -1), s(n, 0) { his.reserve(n); }
 [[gnu::always_inline]] int find(int x) const {
  while(p[x] >= 0) x= p[x];
  return x;
 }
 [[gnu::always_inline]] bool same(int a, int b) const { return find(a) == find(b); }
 [[gnu::always_inline]] int size(int x) const { return -p[find(x)]; }
 // 合併したら true。
 [[gnu::always_inline]] bool unite(int a, int b) {
  a= find(a), b= find(b);
  if(a == b) return false;
  if(p[a] > p[b]) std::swap(a, b);
  his.push_back(Entry{b, p[b], true});
  p[a]+= p[b], p[b]= a, s[a]+= s[b];
  return true;
 }
 // 頂点 v に x を足す。
 [[gnu::always_inline]] void add(int v, long long x) {
  const int r= find(v);
  his.push_back(Entry{r, x, false});
  s[r]+= x;
 }
 // v の成分の和。
 [[gnu::always_inline]] long long component_sum(int v) const { return s[find(v)]; }
 // 積んだ履歴の数。合併 1 回か加算 1 回につき 1 増える。
 [[gnu::always_inline]] int time() const { return (int)his.size(); }
 void rollback(int t) {
  while((int)his.size() > t) {
   const Entry e= his.back();
   his.pop_back();
   if(e.merge) {
    const int a= p[e.v];
    p[a]-= e.x, s[a]-= s[e.v], p[e.v]= e.x;
   } else {
    s[e.v]-= e.x;
   }
  }
 }
};
