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
struct RMQ {
 using T= long long;
 static T ti() { return 0; }
 static T op(T l, T r) { return max(l, r); }
};
signed main() {
 int H, W, h1, w1, h2, w2;
 in >> H >> W >> h1 >> w1 >> h2 >> w2;
 h2= min(h2, h1), w2= min(w2, w1);
 vector A(H + 1, vector<long long>(W + 1));
 for(int i= 1; i <= H; ++i)
  for(int j= 1; j <= W; ++j) in >> A[i][j];
 for(int i= 0; i <= H; ++i)
  for(int j= 0; j < W; ++j) A[i][j + 1]+= A[i][j];
 for(int j= 0; j <= W; ++j)
  for(int i= 0; i < H; ++i) A[i + 1][j]+= A[i][j];
 auto sum= [&](int l, int r, int u, int d) { return A[r][d] - A[l][d] - A[r][u] + A[l][u]; };
 vector<int> xc, yc;
 vector<long long> val;
 for(int i= 0; i + h2 <= H; ++i)
  for(int j= 0; j + w2 <= W; ++j)
   xc.push_back(i), yc.push_back(j), val.push_back(sum(i, i + h2, j, j + w2));
 PointSegmentTree2D<RMQ> seg(xc, yc, val);
 long long ans= 0;
 for(int i= 0; i + h1 <= H; ++i)
  for(int j= 0; j + w1 <= W; ++j) ans= max(ans, sum(i, i + h1, j, j + w1) - seg.prod(i, j, i + h1 - h2 + 1, j + w1 - w2 + 1));
 out << ans << '\n';
 return 0;
}
