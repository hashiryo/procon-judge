// 接尾辞木の節に、根から深さの幅の和を積んでおき、部分文字列の節を引いて答える。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/SuffixTree.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, Q;
 cin >> N >> Q;
 string S;
 cin >> S;
 SuffixTree st(S);
 int n= st.size();
 vector<long long> sum(n);
 for(int i= 0; i + 1 < n; ++i) {
  auto [l, r, h, hh]= st[i];
  sum[i + 1]= sum[i] + (long long)(r - l) * (hh - h);
 }
 while(Q--) {
  int L, R;
  cin >> L >> R, --L;
  int len= R - L;
  int v= st.substr(L, len);
  auto [l, r, h, hh]= st[v];
  cout << sum[v] + (long long)(r - l) * (len - h - 1) << '\n';
 }
 return 0;
}
