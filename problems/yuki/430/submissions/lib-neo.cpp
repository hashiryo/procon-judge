#include <iostream>
#include <vector>
#include <string>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
using namespace std;
int main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 string S;
 cin >> S;
 int n= S.length();
 int M;
 cin >> M;
 vector<string> C(M);
 for(int i= 0; i < M; i++) cin >> C[i];
 AhoCorasickAutomaton<char> ac(C);
 int ans= 0;
 for(int i= 0, s= ac.initial_state(); i < n; i++) {
  int ns= ac.transition(s, S[i]);
  ans+= ac.matched_count(ns);
  s= ns;
 }
 cout << ans << '\n';
 return 0;
}
