#include <iostream>
#include <vector>
#include <array>
#include <tuple>

// rectangle sum だと思うと 制約厳しめ
// N=2*10^5, Q=2*10^5 で 2*4*Q回クエリあるみたいなもん
// TL 3 sec (2500ms ぐらいで通る)

#include "neo/base/ds/2d/PointSegmentTree2D.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Mint= ZMod<998244353>;
struct RSQ {
 using T= array<Mint, 4>;
 static T ti() { return {0, 0, 0, 0}; }
 static T op(const T& l, const T& r) { return {l[0] + r[0], l[1] + r[1], l[2] + r[2], l[3] + r[3]}; }
};
signed main() {
 int N;
 in >> N;
 vector<tuple<int, int, array<Mint, 4>>> v(N);
 for(auto& [x, y, c]: v) in >> x >> y, c= {1, x, y, Mint(x) * y};
 vector<int> xc, yc;
 vector<array<Mint, 4>> val;
 for(auto& [x, y, c]: v) xc.push_back(x), yc.push_back(y), val.push_back(c);
 PointSegmentTree2D<RSQ> seg(xc, yc, val);
 Mint sx= 0, x2s= 0, sy= 0, y2s= 0;
 for(auto& [x, y, c]: v) sx+= x, x2s+= Mint(x) * x, sy+= y, y2s+= Mint(y) * y;
 Mint ans= (x2s + y2s) * N - sx * sx - sy * sy;
 for(auto& [x, y, c]: v) {
  auto [cnt, ax, ay, axy]= seg.prod(0, 0, x, y);
  ans+= (axy - ax * y - ay * x + cnt * x * y) * 2;
 }
 for(auto& [x, y, c]: v) {
  auto [cnt, ax, ay, axy]= seg.prod(x, 0, 0x7fffffff, y);
  ans-= (axy - ax * y - ay * x + cnt * x * y) * 2;
 }
 out << ans << '\n';
 return 0;
}
