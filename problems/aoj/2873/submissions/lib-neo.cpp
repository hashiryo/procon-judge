#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 string S;
 in >> S;
 int N;
 in >> N;
 vector<string> P(N);
 for(int i= 0; i < N; ++i) in >> P[i];
 AhoCorasickAutomaton<char> aho(P);
 int n= S.length();
 int ans= 0;
 for(int i= 0, s= aho.initial_state(); i < n; ++i) {
  int ns= aho.transition(s, S[i]);
  if(aho.is_accept(ns)) ++ans, ns= aho.initial_state();
  s= ns;
 }
 out << ans << '\n';
 return 0;
}
