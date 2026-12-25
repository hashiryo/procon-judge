// https://atcoder.jp/contests/arc097/tasks/arc097_d
// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) で書いたもの。
#include <algorithm>
#include <array>
#include <iostream>
#include <string>
#include <tuple>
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
 string c;
 in >> c;
 using T= array<int, 2>;
 using U= tuple<bool, int, int>;
 auto put_edge= [&](int, int, const T& d) { return d[1] ? U{1, 2 + d[0], d[0] - d[1] + 1} : U{0, 0, 0}; };
 auto op= [&](const U& l, const U& r) {
  auto [b1, x1, y1]= l;
  auto [b2, x2, y2]= r;
  return U{b1 ^ b2, x1 + x2, max(y1, y2)};
 };
 auto put_vertex= [&](int v, const U& d) {
  auto [b, x, y]= d;
  b^= (c[v] == 'B');
  return T{x + b, x - y + !b};
 };
 int ans= 1 << 30;
 for(auto [_, x]: Rerooting<T>(N, es, put_edge, op, U{0, 0, 0}, put_vertex)) ans= min(ans, x);
 out << ans << '\n';
 return 0;
}
