// s を周期 N で繰り返した列の各位置から、t が何回続けて現れるかを、位置ごとの移動先を
// たどって求める。部分列の比較はローリングハッシュ (法 2^61 - 1)。
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string s, t;
 cin >> s >> t;
 int N= s.length(), M= t.length();
 string ss= s;
 for(int i= (M + N - 1) / N; i--;) ss+= s;
 RollingHash rs(ss), rt(t);
 vector<int> next(N, -1);
 auto th= rt.sub(0).hash();
 for(int i= 0; i < N; ++i)
  if(rs.sub(i, i + M).hash() == th) next[i]= (i + M) % N;
 vector<int> dep(N, -1);
 int ans= 0;
 for(int i= 0; i < N; ++i) {
  auto dfs= [&](auto dfs, int v) {
   if(dep[v] != -1) return dep[v];
   int u= next[v];
   if(u == -1) return dep[v]= 0;
   if(u == i) return dep[v]= N;
   return dep[v]= dfs(dfs, u) + 1;
  };
  ans= max(ans, dfs(dfs, i));
 }
 cout << (ans >= N ? -1 : ans) << '\n';
 return 0;
}
