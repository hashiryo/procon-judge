// https://atcoder.jp/contests/dwango2016-prelims/tasks/dwango2016qual_e
#include <sstream>
#include <iostream>
#include <string>
#include <cassert>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
using namespace std;
bool test(int (*solve)(stringstream&, stringstream&), string in, string expected) {
 stringstream scin(in), scout;
 solve(scin, scout);
 return scout.str() == expected;
}
namespace TEST {
signed main(stringstream& scin, stringstream& scout) {
 int N, L;
 scin >> N >> L;
 PiecewiseLinearConvex<int> f;
 for(int prev= -1, t, P; N--; prev= t) {
  scin >> t >> P;
  if(prev != t) f.chmin_cum();
  f.add_abs(1, P);
 }
 scout << f.min().value() << '\n';
 return 0;
}
}
namespace TEST_conj {
signed main(stringstream& scin, stringstream& scout) {
 int N, L;
 scin >> N >> L;
 PiecewiseLinearConvex<int> f;
 f.add_inf(), f.add_inf(true);
 for(int prev= -1, t, P; N--; prev= t) {
  scin >> t >> P;
  if(prev != t) f.add_inf();
  f.add_linear(P);
  f.chmin_slide_win(-1, 1);
  f.add_linear(-P);
 }
 scout << -f(0).value() << '\n';
 return 0;
}
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 stringstream scin, scout;
 scin << cin.rdbuf();
 TEST::main(scin, scout);
 cout << scout.str();
 return 0;
}
