// 単語の接頭辞・接尾辞・全体のハッシュを長さごとに並べ、スレートの長さで引いて数を数える。
// ローリングハッシュは法 2^61 - 1 で、基数はプロセスごとに乱択される。
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/RollingHash.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<vector<uint64_t>> dic(201), dic_p(201), dic_s(201);
 for(int i= 0; i < N; ++i) {
  string word;
  in >> word;
  RollingHash rh(word);
  int n= word.length();
  for(int j= 1; j <= n; ++j) dic_p[j].push_back(rh.sub(0, j).hash());
  for(int j= 0; j < n; ++j) dic_s[n - j].push_back(rh.sub(j).hash());
  dic[n].push_back(rh.sub(0).hash());
 }
 for(int n= 1; n <= 200; ++n) {
  sort(dic_p[n].begin(), dic_p[n].end());
  sort(dic_s[n].begin(), dic_s[n].end());
  sort(dic[n].begin(), dic[n].end());
 }
 auto count= [](vector<uint64_t>* dc, uint64_t x) { return upper_bound(dc->begin(), dc->end(), x) - lower_bound(dc->begin(), dc->end(), x); };
 RollingHash chars("abcdefghijklmnopqrstuvwxyz");
 for(int i= 0; i < M; ++i) {
  string slate;
  in >> slate;
  int m= slate.length();
  int wi= -1;
  for(int j= 0; j < m; ++j)
   if(slate[j] == '?') wi= j;
  RollingHash rh(slate);
  RollingHash::Sub cur= rh.sub(0);
  vector<uint64_t>* dc;
  if(slate[0] == '*') {
   cur= cur.sub(1), --m;
   if(wi != -1) --wi;
   dc= &dic_s[m];
  } else if(slate.back() == '*') {
   cur= cur.sub(0, m - 1), --m;
   dc= &dic_p[m];
  } else {
   dc= &dic[m];
  }
  int ans= 0;
  if(wi == -1) ans= count(dc, cur.hash());
  else
   for(int c= 26; c--;) ans+= count(dc, RollingHash::concat(RollingHash::concat(cur.sub(0, wi).hash(), chars.sub(c, c + 1).hash(), 1), cur.sub(wi + 1).hash(), cur.sub(wi + 1).size()));
  out << ans << '\n';
 }
 return 0;
}
