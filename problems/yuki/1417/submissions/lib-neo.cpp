// lib.cpp と同じ数え上げを NeoLibrary の DFA (neo/algo/count/automata/DFA.hpp) で行う。N 以下の DFA は leq_digits にする。
#include <iostream>
#include <vector>
#include <string>
#include "neo/algo/count/automata/DFA.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 vector alp= {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
 string N;
 in >> N;
 int n= N.length();
 auto tr_prod= [](int s, int c) {
  if(s == -1) return c ? c : -1;
  if(!c) return -2;
  return s * c % 100;
 };
 DFA dfa_prod(alp, -1, tr_prod, [](int s) { return s == 0; }, -2);
 auto dfa= leq_digits(N) & dfa_prod;
 out << dfa.count<Mint>(n) << '\n';
 return 0;
}
