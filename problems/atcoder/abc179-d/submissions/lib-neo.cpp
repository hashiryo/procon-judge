// NeoLibrary の ZMod と sparse_fps::div (neo/base/core/poly/sparse_fps.hpp)。長さ N を渡す。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/sparse_fps.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N, K;
 in >> N >> K;
 vector<Mint> num= {1, -1}, den(N + 2);
 den[0]= 1, den[1]= -1;
 for(int i= 0; i < K; ++i) {
  int L, R;
  in >> L >> R;
  den[L]-= 1;
  den[R + 1]+= 1;
 }
 out << sparse_fps::div(num, den, N)[N - 1] << '\n';
 return 0;
}
