#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/ds/tree/CartesianTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int H, W;
 in >> H >> W;
 vector<int> h(W, 0);
 int ans= 0;
 for(int i= 0; i < H; ++i) {
  for(int j= 0; j < W; ++j) {
   bool c;
   in >> c;
   h[j]= c ? 0 : h[j] + 1;
  }
  CartesianTree ct(h);
  for(int j= 0; j < W; ++j) {
   auto [l, r]= ct.range(j);
   ans= max(ans, h[j] * (r - l));
  }
 }
 out << ans << '\n';
 return 0;
}
