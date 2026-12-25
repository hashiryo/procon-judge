// 接尾辞木の節に、根から深さの幅の和を積んでおき、部分文字列の節を引いて答える。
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
 int N, Q;
 in >> N >> Q;
 string S;
 in >> S;
 SuffixTree st(S);
 int n= st.size();
 vector<long long> sum(n);
 for(int i= 0; i + 1 < n; ++i) {
  auto [l, r, h, hh]= st[i];
  sum[i + 1]= sum[i] + (long long)(r - l) * (hh - h);
 }
 while(Q--) {
  int L, R;
  in >> L >> R, --L;
  int len= R - L;
  int v= st.substr(L, len);
  auto [l, r, h, hh]= st[v];
  out << sum[v] + (long long)(r - l) * (len - h - 1) << '\n';
 }
 return 0;
}
