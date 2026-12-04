// 接尾辞木の節を左からたどり、節の各部分文字列の長さの和を引いていく。k 番目の文字は、
// 当たった節の接尾辞 sa[l] から h + 残りの位置に現れる。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/SuffixTree.hpp"
#include "neo/base/ds/string/suffix_array.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int t;
 cin >> t;
 while(t--) {
  string s;
  cin >> s;
  long long k;
  cin >> k, --k;
  vector<int> sa= suffix_array(s);
  SuffixTree st(sa, lcp_array(s, sa));
  for(auto [l, r, h, hh]: st) {
   long long sum= (long long)(hh - h) * (hh + h + 1) / 2;
   if(k >= sum) {
    k-= sum;
    continue;
   }
   for(int a= h + 1; a <= k; ++a) k-= a;
   cout << s[sa[l] + k] << '\n';
   break;
  }
 }
 return 0;
}
