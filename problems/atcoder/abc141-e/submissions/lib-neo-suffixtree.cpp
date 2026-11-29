// abc141-e (Who Says a Pun?) を、NeoLibrary の接尾辞木で解く。本体は lib-suffixtree.cpp と同じで、
// 接尾辞配列、LCP 配列、接尾辞木、区間の積の表だけを NeoLibrary のものにする。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/range/SparseTable.hpp"
#include "neo/base/ds/string/SuffixTree.hpp"
using namespace std;

struct MinOp {
 using T= int;
 static T op(T a, T b) { return min(a, b); }
};
struct MaxOp {
 using T= int;
 static T op(T a, T b) { return max(a, b); }
};

signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N;
 cin >> N;
 string S;
 cin >> S;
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
 cout << ans << '\n';
 return 0;
}
