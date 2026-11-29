#pragma once
#include <utility>
#include <vector>
// ポテンシャル付き Union-Find。経路圧縮を反復で書き、経路を 1 度配列に取ってから根に向かって畳む形。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける。
// 意味は pot_rec.hpp と同じ。unite(u, v, w) は g(u) = g(v) * w を課し、矛盾すれば false。
// diff(u, v, out) は out = g(v)^-1 * g(u)。potential(u) は g(root)^-1 * g(u)。
// 経路の長さは合併を大きさで寄せるので log2(n) 以下。64 の配列で足りる。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> struct PotUFIter {
 using T= typename G::T;
 std::vector<int> p;
 std::vector<T> w;
 T e= G::ti();
 int path[64];

 explicit PotUFIter(int n= 0): p(n, -1), w(n, G::ti()) {}

 int leader(int x) {
  if(p[x] < 0) return x;
  path[0]= x;
  int d= 1;
  while(p[path[d - 1]] >= 0) path[d]= p[path[d - 1]], ++d;
  const int r= path[d - 1];
  for(int i= d - 2; i >= 0; --i) {
   const int y= path[i], ny= path[i + 1];
   w[y]= G::op(w[ny], w[y]);
   p[y]= r;
  }
  return r;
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
