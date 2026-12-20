#pragma once
// pj testdata crosscheck の愚直解。n <= 24 ほどの小さいグラフで、頂点のすべての部分集合を見て
// 独立集合のうち頂点の数がいちばん多いものを 1 つ返す。
#include <array>
#include <cassert>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>>& es) {
 assert(n <= 24);
 std::vector<unsigned> adj(n, 0);
 for(const auto& e: es) {
  const int u= e[0], v= e[1];
  assert(0 <= u && u < n && 0 <= v && v < n);
  if(u == v) continue;
  adj[u]|= 1u << v;
  adj[v]|= 1u << u;
 }
 unsigned best_mask= 0;
 int best= 0;
 const unsigned lim= 1u << n;
 for(unsigned s= 0; s < lim; ++s) {
  const int pc= __builtin_popcount(s);
  if(pc <= best) continue;
  bool ok= true;
  for(unsigned t= s; t; t&= t - 1) {
   const int v= __builtin_ctz(t);
   if(adj[v] & (s ^ (1u << v))) {
    ok= false;
    break;
   }
  }
  if(ok) best= pc, best_mask= s;
 }
 std::vector<int> res;
 for(int v= 0; v < n; ++v)
  if((best_mask >> v) & 1) res.push_back(v);
 return res;
}
