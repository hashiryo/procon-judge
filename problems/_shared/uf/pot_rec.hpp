#pragma once
#include <utility>
#include <vector>
// ポテンシャル付き Union-Find。経路圧縮は再帰、合併は大きさで寄せる形。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける
// (矛盾の判定に T の operator== を使う)。
// 各頂点 x に群の元 g(x) を割り当て、unite(u, v, w) は g(u) = g(v) * w を課す。同じ成分で成り立てば true、
// 矛盾すれば false。合併したときも true。
// diff(u, v, out) は同じ成分なら out = g(v)^-1 * g(u) を入れて true。potential(u) は g(root)^-1 * g(u)。
// 親 p と親への相対ポテンシャル w は別の配列に持つ。根は p[x] < 0 で、その絶対値が大きさ。根の w は ti() のまま。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> struct PotUFRec {
 using T= typename G::T;
 std::vector<int> p;
 std::vector<T> w;
 T e= G::ti();

 explicit PotUFRec(int n= 0): p(n, -1), w(n, G::ti()) {}

 // w[x] = g(p[x])^-1 * g(x) を保ちながら根まで辿り、x を根に繋ぎ直す。
 int leader(int x) {
  if(p[x] < 0) return x;
  const int r= leader(p[x]);
  w[x]= G::op(w[p[x]], w[x]);
  return p[x]= r;
 }
 int find(int x, T& acc) {
  const int r= leader(x);
  acc= w[x];
  return r;
 }
 int size(int x) { return -p[leader(x)]; }
 T potential(int u) {
  leader(u);
  return w[u];
 }

 // g(u) = g(v) * wuv
 bool unite(int u, int v, const T& wuv) {
  int a= leader(u), b= leader(v);
  T d= G::op(G::op(w[v], wuv), G::inv(w[u]));
  if(a == b) return d == e;
  if(p[a] < p[b]) std::swap(a, b), d= G::inv(d);
  p[b]+= p[a], p[a]= b, w[a]= std::move(d);
  return true;
 }

 bool diff(int u, int v, T& out) {
  const int a= leader(u), b= leader(v);
  if(a != b) return false;
  out= G::op(G::inv(w[v]), w[u]);
  return true;
 }
};
}
