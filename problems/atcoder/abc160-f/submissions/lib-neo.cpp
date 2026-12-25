// lib.cpp の Graph と Rerooting を NeoLibrary の Rerooting (木は辺の列で渡す) に替えたもの。二項係数は NeoLibrary の
// Factorial と ZMod にした。
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<1000000007>;
 Factorial<Mint> F;
 int N;
 in >> N;
 vector<array<int, 2>> es(N - 1);
 for(auto& [a, b]: es) in >> a >> b, --a, --b;
 using Data= pair<int, Mint>;
 auto put_edge= [&](int, int, const Data& d) { return d; };
 auto op= [&](const Data& l, const Data& r) { return Data{l.first + r.first, F.nCr(l.first + r.first, l.first) * l.second * r.second}; };
 auto put_vertex= [&](int, const Data& d) { return Data{d.first + 1, d.second}; };
 for(auto [_, x]: Rerooting<Data>(N, es, put_edge, op, Data{0, 1}, put_vertex)) out << x << '\n';
 return 0;
}
