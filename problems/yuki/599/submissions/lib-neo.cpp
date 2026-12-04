// 中心から外へ向かう長さ i の部分列の組がすべて回文になるかを試す O(N^2) の数え上げ。
// 部分列の比較はローリングハッシュ (法 2^61 - 1)。
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<1000000007>;
 string S;
 cin >> S;
 int n= S.length();
 RollingHash rh(S);
 vector<Mint> dp(n / 2 + 1);
 dp[0]= 1;
 Mint ans= 0;
 for(int i= 0; i <= n / 2; ++i) {
  for(int j= 0; j < i; ++j)
   if(rh.sub(j, i) == rh.sub(n - i, n - j)) dp[i]+= dp[j];
  ans+= dp[i];
 }
 cout << ans;
 return 0;
}
