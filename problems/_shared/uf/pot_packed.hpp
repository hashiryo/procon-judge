#pragma once
#include <utility>
#include <vector>
// ポテンシャル付き Union-Find。親と親への相対ポテンシャルを 1 つの配列の要素にまとめ、経路圧縮は再帰で書く形。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける。
// 意味は pot_rec.hpp と同じ。unite(u, v, w) は g(u) = g(v) * w を課し、矛盾すれば false。
// 根は e[x].p < 0 で、その絶対値が大きさ。根の e[x].w は ti() のまま。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> struct PotUFPacked {
 using T= typename G::T;
 struct Elem {
  int p;
  T w;
 };
 std::vector<Elem> e;
 T id= G::ti();

 explicit PotUFPacked(int n= 0): e(n, Elem{-1, G::ti()}) {}

 int leader(int x) {
  if(e[x].p < 0) return x;
  const int r= leader(e[x].p);
  e[x].w= G::op(e[e[x].p].w, e[x].w);
  return e[x].p= r;
 }
 int find(int x, T& acc) {
  const int r= leader(x);
  acc= e[x].w;
  return r;
 }
 int size(int x) { return -e[leader(x)].p; }
 T potential(int u) {
  leader(u);
  return e[u].w;
 }

 // g(u) = g(v) * wuv
 bool unite(int u, int v, const T& wuv) {
  int a= leader(u), b= leader(v);
  T d= G::op(G::op(e[v].w, wuv), G::inv(e[u].w));
  if(a == b) return d == id;
  if(e[a].p < e[b].p) std::swap(a, b), d= G::inv(d);
  e[b].p+= e[a].p, e[a].p= b, e[a].w= std::move(d);
  return true;
 }

 bool diff(int u, int v, T& out) {
  const int a= leader(u), b= leader(v);
  if(a != b) return false;
  out= G::op(G::inv(e[v].w), e[u].w);
  return true;
 }
};
}
