#pragma once
// lib-neo-seg2d-coords.cpp と同じ解き方で、点の木を _shared/seg2d/blk.hpp にしたもの。座標は long long のまま渡す。
#include <array>
#include <vector>
#include "_shared/seg2d/blk.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
struct RSQ {
 using T = int;
 static T ti() { return 0; }
 static T op(T a, T b) { return a + b; }
};
template <int G, bool FIX> void solve_s8pc() {
 Scanner in;
 Printer out;
 int N, D, E;
 in >> N >> D >> E;
 std::vector<int> A(N);
 for (int& a : A) in >> a;
 std::vector<std::array<long long, 2>> v[2][3];
 auto dfs = [&](auto& dfs, int i, int s, int g, int e, long long x, long long y) {
  if (s == g) return void(v[i][e].push_back({x, y}));
  dfs(dfs, i, s + 1, g, e, x - A[s], y - A[s]), dfs(dfs, i, s + 1, g, e, x + A[s], y), dfs(dfs, i, s + 1, g, e, x, y + A[s]);
  if (e < E) dfs(dfs, i, s + 1, g, e + 1, x, y);
 };
 const int n = N / 2;
 dfs(dfs, 0, 0, n, 0, 0, 0), dfs(dfs, 1, n, N, 0, 0, 0);
 long long ans = 0;
 for (int e = 0; e <= E; ++e) {
  std::vector<long long> x, y;
  for (auto& p : v[1][e]) x.push_back(p[0]), y.push_back(p[1]);
  const seg2d::Blocks<RSQ, long long, G, FIX> t(x, y, std::vector<int>(x.size(), 1));
  for (int f = 0; e + f <= E; ++f)
   for (auto& p : v[0][f]) ans += t.prod(-D - p[0], -D - p[1], D - p[0] + 1, D - p[1] + 1);
 }
 out << ans << '\n';
}
