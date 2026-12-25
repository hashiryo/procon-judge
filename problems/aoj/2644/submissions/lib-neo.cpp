// 接尾辞配列を作り、x と y の接尾辞の区間を二分探索で求める。両方の区間の接尾辞の
// 最小と最大は、接尾辞配列の上の SparseTable で引く。
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include "neo/base/ds/range/SparseTable.hpp"
#include "neo/base/ds/string/suffix_array.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct Mn {
 using T= int;
 static T op(T a, T b) { return min(a, b); }
};
struct Mx {
 using T= int;
 static T op(T a, T b) { return max(a, b); }
};
signed main() {
 string S;
 in >> S;
 vector<int> sa= suffix_array(S);
 SparseTable<Mn> mn(sa);
 SparseTable<Mx> mx(sa);
 // P を接頭辞に持つ接尾辞の、接尾辞配列の上の区間 [l, r)。
 auto pattern_matching= [&](const string& P) {
  const int n= S.length(), m= P.length();
  if(n < m) return pair{0, 0};
  auto f1= [&](int h) { return S.compare(h, m, P) < 0; };
  auto f2= [&](int h) { return S.compare(h, m, P) <= 0; };
  auto L= partition_point(sa.begin(), sa.end(), f1), R= partition_point(L, sa.end(), f2);
  return pair{int(L - sa.begin()), int(R - sa.begin())};
 };
 int m;
 in >> m;
 while(m--) {
  string x, y;
  in >> x >> y;
  auto [lx, rx]= pattern_matching(x);
  auto [ly, ry]= pattern_matching(y);
  if(rx == lx || ry == ly) out << 0 << '\n';
  else {
   int X= mn.prod(lx, rx), Y= mx.prod(ly, ry);
   if(X + (int)x.length() > Y + (int)y.length()) out << 0 << '\n';
   else out << Y - X + (int)y.length() << '\n';
  }
 }
 return 0;
}
