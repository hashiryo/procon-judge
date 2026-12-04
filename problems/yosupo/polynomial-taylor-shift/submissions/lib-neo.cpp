// NeoLibrary の taylor_shift (neo/base/core/poly/taylor_shift.hpp) で f(x + c) を求める。
// 今の Library の lib.cpp (mylib/fft/Polynomial.hpp の a(x + c)) と同じ入出力の形。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/taylor_shift.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 int N, c;
 cin >> N >> c;
 vector<Mint> a(N);
 for(int i= 0; i < N; i++) cin >> a[i];
 auto b= taylor_shift(a, Mint(c));
 b.resize(N);
 for(int i= 0; i < N; i++) cout << b[i] << " \n"[i == N - 1];
 return 0;
}
