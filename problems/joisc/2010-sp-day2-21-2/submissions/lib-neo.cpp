#include <iostream>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 int N;
 in >> N;
 string S;
 in >> S;
 int M= S.length();
 vector<string> t(N);
 for(int i= 0; i < N; i++) in >> t[i];
 AhoCorasickAutomaton<char> ac(t);
 vector<int> dp(M + 1, 1 << 30);
 dp[0]= 0;
 for(int i= 0, s= ac.initial_state();;) {
  auto ps= ac.matched(s);
  for(int j: ps) {
   int l= t[j].length();
   if(l == i) dp[i]= 1;
   for(int k= i - 1; k >= 0 && k > i - l; k--) {
    dp[i]= min(dp[i], dp[k] + 1);
   }
  }
  if(i == M) break;
  s= ac.transition(s, S[i++]);
 }
 out << dp[M] << '\n';
 return 0;
}
