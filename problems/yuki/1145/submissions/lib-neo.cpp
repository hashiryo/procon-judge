// NeoLibrary の poly_product と fps::log (neo/base/core/poly/) で Σ_i A_i^k を出す。
// 今の Library の lib.cpp (mylib/fft/FormalPowerSeries.hpp) と同じ算法:
// Π (1 - A_i x) を掛けて log を取り、-k [x^k] log が Σ A_i^k。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_product.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N, M;
 in >> N >> M;
 vector<vector<Mint>> fs(N);
 for(int i= 0; i < N; i++) {
  Mint A;
  in >> A;
  fs[i]= {Mint(1), -A};
 }
 auto f= poly_product(fs, M + 1);
 auto ans= fps::log(f, M + 1);
 for(int i= 1; i <= M; i++) out << -ans[i] * i << " \n"[i == M];
 return 0;
}
