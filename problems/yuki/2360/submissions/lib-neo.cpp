// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) と ZMod で書いたもの。
#include <array>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 vector<string> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 vector<array<int, 2>> es(N - 1);
 for(auto& [a, b]: es) in >> a >> b, --a, --b;
 using T= pair<int, Mint>;
 auto put_edge= [&](int, int, const T& d) { return d; };
 auto op= [&](const T& l, const T& r) { return T{l.first + r.first, l.second + r.second}; };
 auto put_vertex= [&](int v, T d) {
  ++d.first;
  d.second*= Mint(10).pow(A[v].length());
  d.second+= Mint(stoll(A[v])) * Mint(d.first);
  return d;
 };
 Mint ans= 0;
 for(auto [_, x]: Rerooting<T>(N, es, put_edge, op, T(0, Mint()), put_vertex)) ans+= x;
 out << ans << "\n";
 return 0;
}
