// テキストの接尾辞配列を作り、パターンを接頭辞に持つ接尾辞の区間を二分探索で求める。
// 区間が空でなければ出現する。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/suffix_array.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string t;
 cin >> t;
 vector<int> sa= suffix_array(t);
 int Q;
 cin >> Q;
 while(Q--) {
  string p;
  cin >> p;
  int n= t.length(), m= p.length();
  int l= 0, r= 0;
  if(n >= m) {
   auto f1= [&](int h) { return t.compare(h, m, p) < 0; };
   auto f2= [&](int h) { return t.compare(h, m, p) <= 0; };
   auto L= partition_point(sa.begin(), sa.end(), f1), R= partition_point(L, sa.end(), f2);
   l= L - sa.begin(), r= R - sa.begin();
  }
  cout << (r > l) << '\n';
 }
 cout << flush;
 return 0;
}
