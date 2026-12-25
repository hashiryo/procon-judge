// NeoLibrary の ZMod と sparse_fps::pow。長さ N + 1 を渡す。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/sparse_fps.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
int main() {
 using Mint= ZMod<998244353>;
 int N, M;
 in >> N >> M;
 std::vector<Mint> f(N + 1);
 f[0]= 1;
 for(int i= 0; i < M; i++) {
  int l;
  in >> l;
  f[l]= 1;
 }
 auto g= sparse_fps::pow(f, N + 1, N + 1);
 out << g[N] / (N + 1) << '\n';
 return 0;
}
