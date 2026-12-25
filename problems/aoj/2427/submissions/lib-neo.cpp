// ポテンシャルUF
#include <iostream>
#include <unordered_map>
#include <vector>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long dist;
 in >> dist;
 int n;
 in >> n;
 vector<long long> S(n);
 for(int i= 0; i < n; ++i) in >> S[i];
 int m;
 in >> m;
 vector<long long> D(m);
 for(int i= 0; i < m; ++i) in >> D[i];
 vector<pair<int, int>> ps;
 for(int i= n; i--;)
  for(int j= i; j--;) ps.emplace_back(j, i);
 int N= ps.size();
 long long ans= 1ll << 60;
 vector<long long> diff(N);
 auto dfs= [&](auto&& dfs, int i) -> void {
  if(i == N) {
   PotentializedUnionFind<long long> uf(n);
   for(int i= N; i--;) {
    auto [a, b]= ps[i];
    if(diff[i] < 0) continue;
    if(uf.unite(b, a, diff[i]) == 2) return;
   }
   vector<long long> s(n), g(n);
   for(int i= n; i--;) s[i]= uf.potential(i), g[i]= s[i] + S[i] * dist;
   for(auto [a, b]: ps) {
    if(!uf.same(a, b)) return;
    if(*uf.diff(b, a) < 1) return;
    if(g[a] > g[b]) {
     bool ok= false;
     for(int k= m; k--;) ok|= s[a] + S[a] * D[k] == s[b] + S[b] * D[k];
     if(!ok) return;
    }
   }
   for(int k= m; k--;) {
    unordered_map<long long, int> memo;
    for(int l= n; l--;) memo[s[l] + S[l] * D[k]]++;
    for(auto [_, cnt]: memo)
     if(cnt > 2) return;
   }
   ans= min(ans, *max_element(g.begin(), g.end()) - s[0]);
   return;
  }
  auto [a, b]= ps[i];
  long long ga= S[a] * dist, gb= S[b] * dist;
  if(gb + 1 >= ga) diff[i]= 1, dfs(dfs, i + 1);
  if(gb + 1 <= ga) diff[i]= ga - gb, dfs(dfs, i + 1);
  if(S[a] > S[b])
   for(int k= m; k--;) diff[i]= (S[a] - S[b]) * D[k], dfs(dfs, i + 1);
  diff[i]= -1, dfs(dfs, i + 1);
 };
 dfs(dfs, 0);
 out << ans << '\n';
 return 0;
}
