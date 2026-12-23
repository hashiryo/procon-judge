// NeoLibrary の det (neo/algo/compute/linalg/det.hpp) で行列木定理。根 r から出る全域有向木の数は、入次数のラプラシアン (対角に入次数、
// u → v の辺で (u, v) に -1) から行 r と列 r を除いた行列式。
#include <utility>
#include <vector>
#include "neo/algo/compute/linalg/det.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
int main() {
 using Z= ZMod<998244353>;
 ScannerSimd in;
 Printer out;
 int N, M, r;
 in >> N >> M >> r;
 std::vector<std::pair<int, int>> es(M);
 in >> es;
 auto id= [&](int x) { return x < r ? x : x - 1; };
 Matrix<Z> L(N - 1, N - 1);
 for(auto [u, v]: es) {
  if(u == v || v == r) continue;
  L[id(v)][id(v)]+= Z::raw(1);
  if(u != r) L[id(u)][id(v)]-= Z::raw(1);
 }
 out.print(det(std::move(L)));
}
