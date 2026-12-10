// https://atcoder.jp/contests/kupc2016/tasks/kupc2016_h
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
 int N;
 scin >> N;
 long long A[N], B[N];
 for(int i= 0; i < N; ++i) scin >> A[i];
 for(int i= 0; i < N; ++i) scin >> B[i];
 PiecewiseLinearConvex<long long> f;
 f.add_inf();
 for(int i= 0; i < N; ++i) {
  f.chmin_cum();
  f.shift(B[i] - A[i]);
  if(i < N - 1) f.add_abs(1, 0);
 }
 scout << (long long)f(0).value() << '\n';
 return 0;
}
}
namespace TEST_conj {
signed main(stringstream& scin, stringstream& scout) {
 int N;
 scin >> N;
 long long A[N], B[N];
 for(int i= 0; i < N; ++i) scin >> A[i];
 for(int i= 0; i < N; ++i) scin >> B[i];
 PiecewiseLinearConvex<long long> f;
 for(int i= 0; i < N; ++i) {
  f.add_inf();
  f.add_linear(-B[i] + A[i]);
  if(i < N - 1) f.chmin_slide_win(-1, 1);
 }
 scout << (long long)-f.min().value() << '\n';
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
