// lib.cpp と同じ DP を NeoLibrary の DFA (neo/algo/count/automata/DFA.hpp) で回す。N 以下の DFA は、下の桁から読む leq_digits_lsb にする。
#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/algo/count/automata/DFA.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long N;
 in >> N;
 auto dfa= leq_digits_lsb(N, 10);
 auto op= [](long long l, long long r) { return max(l, r); };
 auto f= [](long long x, int c, int) { return x + c; };
 out << dfa.dp(60, op, 0ll, f, 0ll) << '\n';
 return 0;
}
