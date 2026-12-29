// https://atcoder.jp/contests/s8pc-1/tasks/s8pc_1_h
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include "neo/base/ds/2d/PointSegmentTree2D.hpp"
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
 // Neo の 2 次元セグメント木の座標は int なので、点の座標と問いの境をまとめて順位に直す。
 vector<long long> xt, yt;
 for(int i= 0; i < 2; i++)
  for(int e= 0; e <= E; e++)
   for(auto& p: v[i][e]) xt.push_back(p[0]), yt.push_back(p[1]);
 for(int f= 0; f <= E; f++)
  for(auto& p: v[0][f]) {
   xt.push_back(-D - p[0]), xt.push_back(D - p[0] + 1);
   yt.push_back(-D - p[1]), yt.push_back(D - p[1] + 1);
  }
 sort(xt.begin(), xt.end()), xt.erase(unique(xt.begin(), xt.end()), xt.end());
 sort(yt.begin(), yt.end()), yt.erase(unique(yt.begin(), yt.end()), yt.end());
 auto xr= [&](long long t) { return (int)(lower_bound(xt.begin(), xt.end(), t) - xt.begin()); };
 auto yr= [&](long long t) { return (int)(lower_bound(yt.begin(), yt.end(), t) - yt.begin()); };
 long long ans= 0;
 for(int e= 0; e <= E; ++e) {
  vector<int> xc, yc;
  vector<int> val;
  for(auto& p: v[1][e]) xc.push_back(xr(p[0])), yc.push_back(yr(p[1])), val.push_back(1);
  PointSegmentTree2D<RSQ> seg(xc, yc, val);
  for(int f= 0; e + f <= E; ++f) {
   for(int i= v[0][f].size(); i--;) {
    auto [a, b]= v[0][f][i];
    ans+= seg.prod(xr(-D - a), yr(-D - b), xr(D - a + 1), yr(D - b + 1));
   }
  }
 }
 out << ans << '\n';
 return 0;
}
