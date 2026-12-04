// 部分文字列 S[l, r) から 1 文字ずらした 2 本のハッシュを比べ、最初に違う位置を
// 最長共通接頭辞で飛ばして判定する。ローリングハッシュは法 2^61 - 1。
#include <algorithm>
#include <iostream>
#include <string>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string S;
 cin >> S;
 RollingHash rh(S);
 int Q;
 cin >> Q;
 while(Q--) {
  int l, r, t;
  cin >> l >> r >> t, l--;
  int n= r - l;
  auto rhT= rh.sub(l, l + n);
  auto a= rhT.sub(0, n - t), b= rhT.sub(t, n);  // 今の Library の sub(t, n - t) は (始まり, 長さ)
  int s= lcp(a, b);
  if(s >= n - t) {
   cout << "Yes" << '\n';
   continue;
  }
  if(s < t) {
   if(a.sub(s + 1) == b.sub(s + 1)) {
    cout << "Yes" << '\n';
    continue;
   }
  }
  if(s + t > n - t) {
   cout << (a.sub(s + 1) == b.sub(s + 1) ? "Yes" : "No") << '\n';
   continue;
  }
  bool isok= a.sub(s + 1, s + t) == b.sub(s + 1, s + t);
  if(t + s + t < n) {
   isok&= S[l + s] == S[l + t + s + t];
   isok&= a.sub(s + t + 1) == b.sub(s + t + 1);
  }
  cout << (isok ? "Yes" : "No") << '\n';
 }
 return 0;
}
