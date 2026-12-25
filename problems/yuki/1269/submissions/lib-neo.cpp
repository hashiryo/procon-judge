#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 using Mint= ZMod<1000000007>;
 long long N, L, R;
 in >> N >> L >> R;
 vector<vector<int>> Fs;
 long long fp= 1, fpp= 1;
 if(L <= 1 && 1 <= R) Fs.push_back({1}), Fs.push_back({1});
 while(fp <= R) {
  long long tmp= fpp;
  fpp= fp;
  fp+= tmp;
  if(L <= fp && fp <= R) {
   vector<int> F;
   for(tmp= fp; tmp; tmp/= 10) F.push_back(tmp % 10);
   reverse(F.begin(), F.end());
   Fs.push_back(F);
  }
 }
 AhoCorasickAutomaton<int> ac(Fs);
 int M= ac.size();
 vector<Mint> dp(M);
 dp[0]= 1;
 for(int i= 0; i < N; i++) {
  vector<Mint> next(M);
  for(int s= 0; s < M; s++) {
   for(int k= 0; k < 10; k++) {
    int t= ac.transition(s, k);
    if(ac.is_accept(t)) continue;
    next[t]+= dp[s];
   }
  }
  dp.swap(next);
 }
 out << accumulate(dp.begin(), dp.end(), Mint(0)) - 1 << '\n';
 return 0;
}
