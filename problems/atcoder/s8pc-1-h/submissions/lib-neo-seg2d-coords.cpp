// https://atcoder.jp/contests/s8pc-1/tasks/s8pc_1_h
// lib-neo-seg2d.cpp と同じ解き方で、点の座標を順位に直さずに、座標を long long のまま受ける
// SegTree2DCoords を使う。座標の一覧と、範囲の境の二分探索は型の中で持つ。
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include "neo/base/ds/2d/SegTree2D.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct RSQ {
 using T= int;
 static T ti() { return 0; }
 static T op(T a, T b) { return a + b; }
};
signed main() {
 int N, D, E;
 in >> N >> D >> E;
 vector<int> A(N);
 for(int i= 0; i < N; i++) in >> A[i];
 vector<array<long long, 2>> v[2][3];
 auto dfs= [&](auto& dfs, int i, int s, int g, int e, long long x, long long y) {
  if(s == g) {
   v[i][e].push_back({x, y});
   return;
  }
  dfs(dfs, i, s + 1, g, e, x - A[s], y - A[s]);
  dfs(dfs, i, s + 1, g, e, x + A[s], y);
  dfs(dfs, i, s + 1, g, e, x, y + A[s]);
  if(e < E) dfs(dfs, i, s + 1, g, e + 1, x, y);
 };
 int n= N / 2;
 dfs(dfs, 0, 0, n, 0, 0, 0);
 dfs(dfs, 1, n, N, 0, 0, 0);
 long long ans= 0;
 for(int e= 0; e <= E; ++e) {
  // 後半の点を、座標をそのまま渡して載せる。
  vector<long long> xc, yc;
  vector<int> val;
  for(auto& p: v[1][e]) xc.push_back(p[0]), yc.push_back(p[1]), val.push_back(1);
  SegTree2DCoords<RSQ, int, long long> seg(xc, yc, val);
  for(int f= 0; e + f <= E; ++f)
   for(auto& p: v[0][f]) ans+= seg.prod(-D - p[0], -D - p[1], D - p[0] + 1, D - p[1] + 1);
 }
 out << ans << '\n';
 return 0;
}
