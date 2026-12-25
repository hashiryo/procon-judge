// S + "$" + T の接尾辞配列と LCP 配列を作り、S の各位置から T の接尾辞との最長共通接頭辞を
// 接尾辞配列の上で隣り合う T の接尾辞から引く。SuffixLCP の suffix_array() で接尾辞配列を、
// lcp(i, j) で LCP を外から引く (接尾辞配列と順位の表を自分で組まない)。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/SuffixLCP.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string S, T;
 in >> S >> T;
 int k;
 in >> k;
 int n= S.length();
 S+= "$" + T;
 SuffixLCP lcp(S);
 const vector<int> sa= lcp.suffix_array();
 const int N= S.length();
 vector<int> len(n);
 for(int k= 0, j= -1; k < N; ++k) {
  if(int i= sa[k]; i < n) {
   if(j != -1) len[i]= max(len[i], lcp.lcp(i, j));
  } else if(i > n) j= i;
 }
 for(int k= N, j= -1; k--;) {
  if(int i= sa[k]; i < n) {
   if(j != -1) len[i]= max(len[i], lcp.lcp(i, j));
  } else if(i > n) j= i;
 }
 vector<int> dp(n + 1);
 dp[0]= 1, dp[1]= -1;
 for(int i= 0; i < n; dp[i + 1]+= dp[i], ++i) {
  if(!dp[i]) continue;
  if(len[i] < k) continue;
  ++dp[i + k];
  if(i + len[i] + 1 <= n) --dp[i + len[i] + 1];
 }
 out << (dp[n] ? "Yes" : "No") << '\n';
 return 0;
}
