// NeoLibrary の ZMod と sparse_fps::pow_of_div (neo/base/core/poly/sparse_fps.hpp)。長さ M + 1 を渡す。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/sparse_fps.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N, M;
 in >> N >> M;
 if(M-= --N; M < 0) {
  out << 0 << '\n';
  return 0;
 }
 auto F= sparse_fps::pow_of_div<Mint>({1, 1}, {1, 0, 0, -1}, N, M + 1);
 for(int i= 1; i <= M; i++) F[i]+= F[i - 1];
 for(int i= 1; i <= M; i++) F[i]+= F[i - 1];
 out << F[M] << '\n';
 return 0;
}
