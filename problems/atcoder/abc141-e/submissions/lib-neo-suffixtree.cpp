// abc141-e (Who Says a Pun?) を、NeoLibrary の接尾辞木で解く。本体は lib-suffixtree.cpp と同じで、
// 接尾辞配列、LCP 配列、接尾辞木、区間の積の表だけを NeoLibrary のものにする。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/range/SparseTable.hpp"
#include "neo/base/ds/string/SuffixTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;

struct MinOp {
 using T= int;
 static T op(T a, T b) { return min(a, b); }
};
struct MaxOp {
 using T= int;
 static T op(T a, T b) { return max(a, b); }
};

signed main() {
 int N;
 in >> N;
 string S;
 in >> S;
 const vector<int> sa= suffix_array(S);
 const vector<int> lcp= lcp_array(S, sa);
 SuffixTree st(sa, lcp);
 SparseTable<MinOp> sa_mn(sa);
 SparseTable<MaxOp> sa_mx(sa);
 int ans= 0;
 for(auto [l, r, h, hh]: st) {
  int i= sa_mn.prod(l, r), j= sa_mx.prod(l, r);
  ans= max(ans, min(j - i, hh));
 }
 out << ans << '\n';
 return 0;
}
