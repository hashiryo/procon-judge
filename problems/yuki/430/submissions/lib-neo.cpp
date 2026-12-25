#include <iostream>
#include <vector>
#include <string>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 string S;
 in >> S;
 int n= S.length();
 int M;
 in >> M;
 vector<string> C(M);
 for(int i= 0; i < M; i++) in >> C[i];
 AhoCorasickAutomaton<char> ac(C);
 int ans= 0;
 for(int i= 0, s= ac.initial_state(); i < n; i++) {
  int ns= ac.transition(s, S[i]);
  ans+= ac.matched_count(ns);
  s= ns;
 }
 out << ans << '\n';
 return 0;
}
