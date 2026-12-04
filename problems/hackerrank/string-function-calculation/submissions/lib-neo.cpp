// 接尾辞木の節ごとに、出現する接尾辞の数 r - l と深さ hh の積の最大を求める。
#include <iostream>
#include <string>
#include "neo/base/ds/string/SuffixTree.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string t;
 cin >> t;
 SuffixTree st(t);
 long long ans= 0;
 for(auto [l, r, h, hh]: st) {
  ans= max(ans, (long long)(r - l) * hh);
 }
 cout << ans << '\n';
 return 0;
}
