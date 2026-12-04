// 各接尾辞の接頭辞の最短周期を接頭辞関数で求め、周期になっている接頭辞の個数を数える。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/prefix_function.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string s;
 cin >> s;
 int N= s.length();
 long long ans= 0;
 for(int i= 0; i < N; ++i) {
  auto pf= prefix_function(s.substr(i));
  int n= pf.size();
  vector<int> p(n);
  for(int j= 0; j < n; ++j) p[j]= (j + 1) - pf[j];
  for(int j= 0; j < n; ++j) {
   int len= j + 1;
   if(len % p[j] == 0 && len >= p[j] * 2) ans+= (len / p[j] - 1) * 2;
   ans+= 1;
  }
 }
 cout << ans << '\n';
 return 0;
}
