// lib.cpp と同じ 4 つの DFA の積を NeoLibrary の DFA (neo/algo/count/automata/DFA.hpp) で数える。y ≤ N は、下の桁から読む
// leq_digits_lsb を、記号 (x の桁, y の桁) の y の桁を読む map_symbols で写して表す。
#include <iostream>
#include <vector>
#include <array>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/count/automata/DFA.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 using symbol_t= array<int, 2>;
 vector<symbol_t> alp= {{0, 0}, {0, 1}, {1, 0}, {1, 1}};
 int64_t N;
 in >> N;
 auto dfa_le= leq_digits_lsb(N, 2).map_symbols(alp, [](symbol_t c) { return c[1]; });
 auto tr_xy= [&](bool s, symbol_t c) {
  if(c[0] < c[1]) s= 1;
  else if(c[0] > c[1]) s= 0;
  return s;
 };
 DFA dfa_xy(alp, false, tr_xy, [](bool s) { return s; });
 auto tr_ax= [&](bool s, symbol_t c) {
  bool a= c[0] & c[1], x= c[0] ^ c[1];
  if(a < x) s= 1;
  else if(a > x) s= 0;
  return s;
 };
 DFA dfa_ax(alp, false, tr_ax, [](bool s) { return s; });
 auto tr_xo= [&](bool s, symbol_t c) {
  bool x= c[0] ^ c[1], o= c[0] | c[1];
  if(x < o) s= 1;
  else if(x > o) s= 0;
  return s;
 };
 DFA dfa_xo(alp, false, tr_xo, [](bool s) { return s; });
 auto dfa= dfa_le & dfa_xy & dfa_ax & dfa_xo;
 out << dfa.count<Mint>(60) << '\n';
 return 0;
}
