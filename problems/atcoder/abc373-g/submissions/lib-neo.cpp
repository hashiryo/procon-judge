// NeoLibrary の assignment (neo/algo/optimize/matching/assignment.hpp) で書いたもの。長さの和が最小の完全マッチングは交差しないので、距離を
// double の行列にして assignment に渡し、行ごとの列をそのまま出す。
#include <cmath>
#include <cstdio>
#include <vector>
#include "neo/algo/optimize/matching/assignment.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
Scanner in;
Printer out;
int main() {
 int n;
 in >> n;
 std::vector<long long> x(2 * n), y(2 * n);
 for(int i= 0; i < 2 * n; ++i)
  in >> x[i] >> y[i];
 std::vector<double> d((size_t)n * n);
 for(int i= 0; i < n; ++i)
  for(int j= 0; j < n; ++j) {
   const long long dx= x[i] - x[n + j], dy= y[i] - y[n + j];
   d[(size_t)i * n + j]= std::sqrt(double(dx * dx + dy * dy));
  }
 const auto r= ::assignment(n, n, d);
 for(int i= 0; i < n; ++i) out << r.col[i] + 1 << char(i + 1 == n ? '\n' : ' ');
}
