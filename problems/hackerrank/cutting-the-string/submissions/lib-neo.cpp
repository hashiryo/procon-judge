// 各接尾辞の接頭辞の最短周期を接頭辞関数で求め、周期になっている接頭辞の個数を数える。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/prefix_function.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string s;
 in >> s;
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
 out << ans << '\n';
 return 0;
}
