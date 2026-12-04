// S + "$" + T の接尾辞配列と LCP 配列を作り、S の各位置から T の接尾辞との最長共通接頭辞を
// 接尾辞配列の上で隣り合う T の接尾辞から引く。LCP は区間最小で求める。
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/range/RangeMin.hpp"
#include "neo/base/ds/string/suffix_array.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string S, T;
 cin >> S >> T;
 int k;
 cin >> k;
 int n= S.length();
 S+= "$" + T;
 vector<int> sa= suffix_array(S);
 vector<int> lc= lcp_array(S, sa);
 int N= S.length();
 vector<int> rnk(N);
 for(int i= 0; i < N; ++i) rnk[sa[i]]= i;
 RangeMin rm(vector<unsigned>(lc.begin(), lc.end()));
 auto lcp= [&](int i, int j) {
  if(i == j) return N - i;
  int l= rnk[i], r= rnk[j];
  if(l > r) swap(l, r);
  return int(rm.min(l, r));
 };
 vector<int> len(n);
 for(int k= 0, j= -1; k < N; ++k) {
  if(int i= sa[k]; i < n) {
   if(j != -1) len[i]= max(len[i], lcp(i, j));
  } else if(i > n) j= i;
 }
 for(int k= N, j= -1; k--;) {
  if(int i= sa[k]; i < n) {
   if(j != -1) len[i]= max(len[i], lcp(i, j));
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
 cout << (dp[n] ? "Yes" : "No") << '\n';
 return 0;
}
