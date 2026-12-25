// abc213-f (Common Prefixes) を、NeoLibrary の接尾辞木で解く。本体は lib-suffixtree.cpp と同じで、
// 接尾辞配列、LCP 配列、接尾辞木だけを NeoLibrary のものにする。道の区間は、今の Library の HLD が
// 区間の並びを返すのに対し、NeoLibrary の HLD は区間ごとに関数を呼ぶ形なので、その形で足す。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/SuffixTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;

signed main() {
 int N;
 in >> N;
 string S;
 in >> S;
 const vector<int> sa= suffix_array(S);
 const vector<int> lcp= lcp_array(S, sa);
 SuffixTree st(sa, lcp);
 int n= st.size();
 vector<long long> sum(n + 1);
 for(int s= 0; s < n; ++s) {
  int v= st.tree.to_vertex(s);
  auto [l, r, h, hh]= st[v];
  sum[s + 1]= sum[s] + (long long)(hh - h) * (r - l);
 }
 for(int i= 0; i < N; ++i) {
  long long ans= 0;
  int v= st.substr(i);
  st.tree.path(0, v, [&](int a, int b) { ans+= sum[max(a, b) + 1] - sum[min(a, b)]; });
  out << ans << '\n';
 }
 return 0;
}
