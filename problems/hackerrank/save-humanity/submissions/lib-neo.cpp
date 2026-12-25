#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int t;
 in >> t;
 auto check= [&](RollingHash::Sub a, RollingHash::Sub b) {
  int l= lcp(a, b);
  return l == b.size() || a.sub(l + 1) == b.sub(l + 1);
 };
 while(t--) {
  string p, v;
  in >> p >> v;
  RollingHash rhp(p), rhv(v);
  int n= p.size(), m= v.size();
  vector<int> ans;
  for(int i= 0; i + m <= n; ++i)
   if(check(rhp.sub(i, i + m), rhv.sub(0))) ans.push_back(i);
  if(ans.empty()) out << "No Match!" << '\n';
  else
   for(int i= 0, e= ans.size(); i < e; ++i) out << ans[i] << " \n"[i + 1 == e];
 }
 return 0;
}
