// 長さ j の 3 つの部分列が同じになる境目を探す。ローリングハッシュは法 2^61 - 1 で、
// 基数はプロセスごとに乱択される。
#include <iostream>
#include <string>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string S;
 in >> S;
 int n= S.length();
 RollingHash rh(S);
 int ans= -1;
 for(int i= 1; i * 3 < n; ++i) {
  if((n & 1) != (i & 1)) continue;
  int j= (n - i) / 2;
  if(rh.sub(0, j) != rh.sub(j, j + j)) continue;
  if(rh.sub(0, i) != rh.sub(j + j, j + j + i)) continue;
  ans= j;
 }
 out << (ans < 0 ? "mitomerarenaiWA" : "Love " + S.substr(0, ans) + "!") << '\n';
 return 0;
}
