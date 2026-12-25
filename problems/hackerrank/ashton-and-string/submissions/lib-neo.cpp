// 接尾辞木の節を左からたどり、節の各部分文字列の長さの和を引いていく。k 番目の文字は、
// 当たった節の接尾辞 sa[l] から h + 残りの位置に現れる。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/SuffixTree.hpp"
#include "neo/base/ds/string/suffix_array.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int t;
 in >> t;
 while(t--) {
  string s;
  in >> s;
  long long k;
  in >> k, --k;
  vector<int> sa= suffix_array(s);
  SuffixTree st(sa, lcp_array(s, sa));
  for(auto [l, r, h, hh]: st) {
   long long sum= (long long)(hh - h) * (hh + h + 1) / 2;
   if(k >= sum) {
    k-= sum;
    continue;
   }
   for(int a= h + 1; a <= k; ++a) k-= a;
   out << s[sa[l] + k] << '\n';
   break;
  }
 }
 return 0;
}
