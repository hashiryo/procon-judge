// NeoLibrary の det (neo/algo/compute/linalg/det.hpp) で行列木定理。ラプラシアンから行 0 と列 0 を除いた行列式。
#include <utility>
#include <vector>
#include "neo/algo/compute/linalg/det.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
int main() {
 using Z= ZMod<998244353>;
 ScannerSimd in;
 Printer out;
 int N, M;
 in >> N >> M;
 std::vector<std::pair<int, int>> es(M);
 in >> es;
 Matrix<Z> L(N - 1, N - 1);
 for(auto [u, v]: es) {
  if(u == v) continue;
  if(u) L[u - 1][u - 1]+= Z::raw(1);
  if(v) L[v - 1][v - 1]+= Z::raw(1);
  if(u && v) L[u - 1][v - 1]-= Z::raw(1), L[v - 1][u - 1]-= Z::raw(1);
 }
 out.print(det(std::move(L)));
}
