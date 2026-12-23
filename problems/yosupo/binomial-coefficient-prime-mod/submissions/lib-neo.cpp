#include <algorithm>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/nt/factorial.hpp"

int main() {
 ScannerSimd in;
 PrinterSimd out;
 using Z= ZMod<0>;
 int T;
 unsigned m;
 in >> T >> m;
 Z::set_mod(m);
 std::vector<std::pair<int, int>> qs(T);
 in >> qs;
 int mx= 0;
 for(auto [n, k]: qs) mx= std::max(mx, n);
 Factorial<Z> f(mx);
 std::vector<Z> ans(T);
 for(int i= 0; i < T; ++i) ans[i]= f.nCr(qs[i].first, qs[i].second);
 out.print_lines(ans);
}
