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
 int N;
 in >> N;
 vector<array<int, 2>> es(N - 1);
 int d= 0;
 vector<int> c(N);
 for(int i= 0; i < N - 1; ++i) in >> es[i][0] >> es[i][1] >> c[i], --es[i][0], --es[i][1], d= max(d, c[i]);
 using Dat= array<int, 3>;
 auto put_edge= [&](int, int e, Dat dp) {
  dp[0]= max(dp[0], c[e]);
  dp[1]= max(dp[1], d - c[e]);
  dp[2]= min(max(dp[2], c[e]), dp[1]);
  return dp;
 };
 auto op= [&](const Dat& l, const Dat& r) {
  Dat ret;
  ret[0]= max(l[0], r[0]);
  ret[1]= min(max(l[1], r[0]), max(l[0], r[1]));
  ret[2]= min({max(l[2], r[0]), max(l[0], r[2]), max(l[1], r[1])});
  return ret;
 };
 auto put_vertex= [&](int, Dat dp) {
  dp[1]= min(dp[1], dp[0]);
  dp[2]= min(dp[2], dp[1]);
  return dp;
 };
 int ans= d;
 for(auto [_, __, x]: Rerooting<Dat>(N, es, put_edge, op, Dat{0, d, d}, put_vertex)) ans= min(ans, x);
 out << ans << "\n";
 return 0;
}
