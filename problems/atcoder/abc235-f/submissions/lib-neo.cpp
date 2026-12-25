// lib.cpp と同じ DP を NeoLibrary の DFA (neo/algo/count/automata/DFA.hpp) で回す。N 以下の DFA は leq_digits にする。
#include <iostream>
#include <vector>
#include <string>
#include <array>
#include "neo/algo/count/automata/DFA.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 string N;
 int M;
 in >> N >> M;
 int n= N.length();
 int c= 0;
 for(int i= 0; i < M; i++) {
  int C;
  in >> C, c|= 1 << C;
 }
 std::vector<int> alp= {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
 auto tr1= [&](int s, int q) { return s | ((q || s) << q); };
 auto ac1= [&](int s) { return (s & c) == c; };
 DFA dfa_variety(alp, 0, tr1, ac1);
 auto dfa= leq_digits(N) & dfa_variety;
 using T= array<Mint, 2>;
 auto op= [](const T& l, const T& r) { return T{l[0] + r[0], l[1] + r[1]}; };
 auto f= [](const T& v, int a, int) { return T{v[0], v[1] * 10 + v[0] * a}; };
 out << dfa.dp(n, op, T{0, 0}, f, T{1, 0})[1] << '\n';
 return 0;
}
