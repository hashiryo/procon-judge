// lib.cpp と同じ 2 つの DFA の積を NeoLibrary の DFA (neo/algo/count/automata/DFA.hpp) で数える。S より辞書順で小さい文字列の DFA は
// 手で書いたまま。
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
 using Mint= ZMod<998244353>;
 vector<char> alp(26);
 for(int i= 0; i < 26; ++i) alp[i]= 'a' + i;
 int N;
 in >> N;
 string S;
 in >> S;
 auto tr_le= [&](int s, char c) {
  if(s >= N) return s;
  if(c < S[s]) return N + 1;
  if(c > S[s]) return N;
  return s + 1;
 };
 DFA dfa_le(alp, 0, tr_le, [&](int) { return true; }, N);
 auto tr_a= [&](int s, char c) {
  if(c == 'a') ++s;
  return s;
 };
 DFA dfa_1(alp, 0, tr_a, [](int s) { return s == 1; }, 2);
 auto dfa= dfa_le & dfa_1;
 out << dfa.count<Mint>(N) << '\n';
 return 0;
}
