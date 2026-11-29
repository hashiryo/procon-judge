#pragma once
#include <utility>
#include <vector>
// ポテンシャル付き Union-Find。経路圧縮の代わりに、根まで辿りながら各頂点を祖父に繋ぎ替える形 (path splitting)。
// 群 G は using T、static T ti()、static T op(const T&, const T&)、static T inv(const T&) を持つ struct で受ける。
// 意味は pot_rec.hpp と同じ。unite(u, v, w) は g(u) = g(v) * w を課し、矛盾すれば false。
// 全圧縮をしないので、find(x, acc) は根を返しながら acc に g(root)^-1 * g(x) を積む。
// potential(u) は find で acc を取るので、根までの和をそのつど畳む。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
template <class G> struct PotUFHalving {
 using T= typename G::T;
 std::vector<int> p;
 std::vector<T> w;
 T e= G::ti();

 explicit PotUFHalving(int n= 0): p(n, -1), w(n, G::ti()) {}

 // w[x] = g(p[x])^-1 * g(x) を保ちながら根まで辿る。祖父がいる頂点は祖父に繋ぎ替える。
 int find(int x, T& acc) {
  if(p[x] < 0) {
   acc= e;
   return x;
  }
  acc= w[x];
  int cur= p[x];
  while(p[cur] >= 0) {
   const int up= p[cur];
   acc= G::op(w[cur], acc);
   if(p[up] >= 0) w[cur]= G::op(w[up], w[cur]), p[cur]= p[up];
   cur= up;
  }
  return cur;
 }
 int size(int x) {
  T acc;
  return -p[find(x, acc)];
 }
 // 経路の半分化だけでは w[u] が根への値にならないので、積み直して取る。
 T potential(int u) {
  T acc;
  find(u, acc);
  return acc;
 }

 // g(u) = g(v) * wuv
 bool unite(int u, int v, const T& wuv) {
  T pu, pv;
  int a= find(u, pu), b= find(v, pv);
  T d= G::op(G::op(pv, wuv), G::inv(pu));
  if(a == b) return d == e;
  if(p[a] < p[b]) std::swap(a, b), d= G::inv(d);
  p[b]+= p[a], p[a]= b, w[a]= std::move(d);
  return true;
 }

 bool diff(int u, int v, T& out) {
  T pu, pv;
  const int a= find(u, pu), b= find(v, pv);
  if(a != b) return false;
  out= G::op(G::inv(pv), pu);
  return true;
 }
};
}
