#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int t;
 cin >> t;
 auto check= [&](RollingHash::Sub a, RollingHash::Sub b) {
  int l= lcp(a, b);
  return l == b.size() || a.sub(l + 1) == b.sub(l + 1);
 };
 while(t--) {
  string p, v;
  cin >> p >> v;
  RollingHash rhp(p), rhv(v);
  int n= p.size(), m= v.size();
  vector<int> ans;
  for(int i= 0; i + m <= n; ++i)
   if(check(rhp.sub(i, i + m), rhv.sub(0))) ans.push_back(i);
  if(ans.empty()) cout << "No Match!" << '\n';
  else
   for(int i= 0, e= ans.size(); i < e; ++i) cout << ans[i] << " \n"[i + 1 == e];
 }
 return 0;
}
