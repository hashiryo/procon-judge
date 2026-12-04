// S の長さ M の部分列のハッシュを多重集合に入れ、T の 1 文字を変えたハッシュを引く。
// ローリングハッシュは法 2^61 - 1 で、基数はプロセスごとに乱択される。
#include <cstdint>
#include <iostream>
#include <set>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 string S, T;
 cin >> S >> T;
 RollingHash rh(S), rhT(T);
 int N= S.length(), M= T.length();
 multiset<uint64_t> hs;
 for(int i= 0; i + M <= N; i++) hs.insert(rh.sub(i, i + M).hash());
 vector<char> chars(52);
 for(int i= 0; i < 26; i++) chars[i]= 'a' + i;
 for(int i= 0; i < 26; i++) chars[i + 26]= 'A' + i;
 RollingHash rhC(chars);
 int ans= 0;
 for(int i= 0; i < M; ++i)
  for(int j= 0; j < 52; ++j)
   if(T[i] != chars[j]) ans+= hs.count(RollingHash::concat(RollingHash::concat(rhT.sub(0, i).hash(), rhC.sub(j, j + 1).hash(), 1), rhT.sub(i + 1).hash(), rhT.sub(i + 1).size()));
 cout << ans << '\n';
 return 0;
}
