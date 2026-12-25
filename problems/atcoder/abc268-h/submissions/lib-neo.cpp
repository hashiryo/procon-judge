// https://atcoder.jp/contests/abc268/tasks/abc268_h

#include <iostream>
#include <string>
#include <vector>
#include "neo/base/ds/string/AhoCorasickAutomaton.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 string S;
 int N;
 in >> S >> N;
 vector<string> T(N);
 for(int i= 0; i < N; i++) in >> T[i];
 AhoCorasickAutomaton<char> ac(T);
 int ans= 0;
 int s= ac.initial_state();
 for(char c: S) {
  s= ac.transition(s, c);
  if(ac.is_accept(s)) {
   ans++;
   s= ac.initial_state();
  }
 }
 out << ans << '\n';
 return 0;
}
