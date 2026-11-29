#pragma once
#include <algorithm>
#include <cassert>
#include <vector>
// 巻き戻せる xor のポテンシャル付き Union-Find。経路圧縮はせず、合併は大きさで寄せる。
// 親と「親への xor」を 1 つの int に詰める。p[x] < 0 なら根 (常に -1)、そうでなければ
// 親 | (xor << 30)。大きさは別の配列 sz に持ち、履歴には合併で子にした根の番号だけを積む。
// 頂点の数は 2^30 未満。unite(u, v, w) は g(u) = g(v) xor w を課す。
// 戻り値は 0 = 合併した、1 = 同じ成分で成り立っていた、2 = 矛盾した。
// 名前と置き場所は仮で、NeoLibrary にはまだ置かない。
namespace uf {
class UndoPotXor {
 static constexpr int SHIFT= 30, MASK= (1 << SHIFT) - 1;
 std::vector<int> p, sz, his;

 public:
 explicit UndoPotXor(int n): p(n, -1), sz(n, 1) {
  assert(n <= MASK);
  his.reserve(n);
 }
 // acc = 根から x までの xor
 int find(int x, int& acc) const {
  acc= 0;
  while(p[x] >= 0) {
   acc^= p[x] >> SHIFT;
   x= p[x] & MASK;
  }
  return x;
 }
 int potential(int x) const {
  int acc;
  find(x, acc);
  return acc;
 }
 // g(u) = g(v) xor wuv
 int unite(int u, int v, int wuv) {
  int pu, pv;
  int a= find(u, pu), b= find(v, pv);
  const int d= pu ^ pv ^ wuv;
  if(a == b) return d ? 2 : 1;
  if(sz[a] < sz[b]) std::swap(a, b);
  sz[a]+= sz[b], p[b]= a | (d << SHIFT);
  his.push_back(b);
  return 0;
 }
 int time() const { return (int)his.size(); }
 void rollback(int t) {
  assert(0 <= t), assert(t <= (int)his.size());
  while((int)his.size() > t) {
   const int v= his.back();
   his.pop_back();
   const int u= p[v] & MASK;
   sz[u]-= sz[v], p[v]= -1;
  }
 }
};
}
