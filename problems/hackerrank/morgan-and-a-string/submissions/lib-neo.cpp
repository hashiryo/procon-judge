#include <iostream>
#include <string>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int T;
 cin >> T;
 while(T--) {
  string a, b;
  cin >> a >> b;
  int n= a.length(), m= b.length();
  a+= 'Z' + 1, b+= 'Z' + 1;
  RollingHash rha(a), rhb(b);
  for(int i= 0, j= 0; i < n || j < m;) {
   if(rha.sub(i) < rhb.sub(j)) cout << a[i++];
   else cout << b[j++];
  }
  cout << '\n';
 }
 return 0;
}
