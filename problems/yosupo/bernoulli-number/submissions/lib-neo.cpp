// NeoLibrary の bernoulli_numbers (neo/algo/count/nt/bernoulli.hpp) で B_0, ..., B_N を出す。
// 今の Library の lib.cpp (mylib/fft/sequences.hpp の bernoulli) と同じ入出力の形。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/algo/count/nt/bernoulli.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 int N;
 cin >> N;
 auto ans= bernoulli_numbers<Mint>(N);
 for(int i= 0; i <= N; i++) cout << ans[i] << " \n"[i == N];
 return 0;
}
