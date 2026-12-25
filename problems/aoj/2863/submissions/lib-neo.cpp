#include <iostream>
#include <algorithm>
#include <string>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 using Mint= ZMod<1000000007>;
 int N;
 in >> N;
 vector<string> S(N);
 for(int i= 0; i < N; i++) in >> S[i];
 AhoCorasickAutomaton<char> ac(S);
 string t;
 in >> t;
 int M= t.length();
 Mint dp[M + 1];
 fill_n(dp, M + 1, 0);
 dp[0]= 1;
 for(int i= 0, s= ac.initial_state();;) {
  auto ps= ac.matched(s);
  for(int j: ps) {
   int k= i - S[j].length();
   if(k < 0) continue;
   dp[i]+= dp[k];
  }
  if(i == M) break;
  s= ac.transition(s, t[i++]);
 }
 out << dp[M] << '\n';
 return 0;
}
