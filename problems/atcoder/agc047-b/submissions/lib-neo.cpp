// S[i] の 2 文字目以降のハッシュを先頭の文字ごとに数え、各 S[i] の接尾辞と一致する
// ものが何通りあるかを引く。部分列の比較はローリングハッシュ (法 2^61 - 1)。
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<string> S(N);
 for(int i= 0; i < N; ++i) in >> S[i];
 vector<RollingHash> rh;
 rh.reserve(N);
 for(int i= 0; i < N; ++i) rh.emplace_back(S[i]);
 map<uint64_t, vector<int>> mp;
 for(int i= 0; i < N; ++i) {
  int c= S[i][0] - 'a';
  uint64_t h= rh[i].sub(1).hash();
  auto& v= mp[h];
  if(v.empty()) v.resize(26);
  v[c]++;
 }
 long long ans= 0;
 for(int i= 0; i < N; ++i) {
  int n= S[i].length();
  bool used[26];
  fill_n(used, 26, false);
  for(int j= 0; j < n; ++j) {
   used[S[i][j] - 'a']= true;
   uint64_t h= rh[i].sub(j + 1).hash();
   for(int k= 0; k < 26; ++k)
    if(used[k])
     if(auto it= mp.find(h); it != mp.end()) ans+= it->second[k];
  }
 }
 ans-= N;
 out << ans << '\n';
 return 0;
}
