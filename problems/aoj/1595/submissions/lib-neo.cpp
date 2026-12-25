// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) で書いたもの。
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<array<int, 2>> es(N - 1);
 for(auto& [a, b]: es) in >> a >> b, --a, --b;
 auto put_edge= [&](int, int, int d) { return d + 1; };
 auto op= [&](int l, int r) { return max(l, r); };
 auto put_vertex= [&](int, int d) { return d; };
 for(int x: Rerooting<int>(N, es, put_edge, op, 0, put_vertex)) out << 2 * (N - 1) - x << '\n';
 return 0;
}
