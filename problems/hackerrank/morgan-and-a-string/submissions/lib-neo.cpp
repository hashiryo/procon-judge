#include <iostream>
#include <string>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int T;
 in >> T;
 while(T--) {
  string a, b;
  in >> a >> b;
  int n= a.length(), m= b.length();
  a+= 'Z' + 1, b+= 'Z' + 1;
  RollingHash rha(a), rhb(b);
  for(int i= 0, j= 0; i < n || j < m;) {
   if(rha.sub(i) < rhb.sub(j)) out << a[i++];
   else out << b[j++];
  }
  out << '\n';
 }
 return 0;
}
