// lib.cpp の Period を NeoLibrary の FunctionalGraph に替えたもの。to を作る線形漸化式 (法 10000) は NeoLibrary の
// linear_recurrence と ZMod にした。
#include <iostream>
#include <string>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/base/ds/tree/FunctionalGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 constexpr int N= 10000;
 using Mint= ZMod<N>;
 string s;
 in >> s;
 int a= stoi(s);
 long long M, L;
 in >> M >> L;
 vector<int> to(N);
 for(int n= 0; n < N; ++n) {
  auto x= linear_recurrence<Mint>({n, 1}, {0, 1}, M);
  if(M & 1) x-= 1;
  to[n]= x.val();
 }
 string ans= to_string(FunctionalGraph(to).jump(a, L));
 ans= string(4 - ans.length(), '0') + ans;
 out << ans << '\n';
 return 0;
}
