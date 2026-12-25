// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) で書いたもの。
#include <algorithm>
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
 int n;
 in >> n;
 vector<array<int, 2>> es(n - 1);
 vector<int> w(n - 1);
 for(int i= 0; i < n - 1; ++i) in >> es[i][0] >> es[i][1] >> w[i];
 auto put_edge= [&](int, int e, int d) { return d + w[e]; };
 auto op= [&](int l, int r) { return max(l, r); };
 auto put_vertex= [&](int, int d) { return d; };
 Rerooting<int> dp(n, es, put_edge, op, 0, put_vertex);
 out << *max_element(dp.begin(), dp.end()) << '\n';
 return 0;
}
