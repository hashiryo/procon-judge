#include "neo/algo/compute/nt/StirlingNumber.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"

signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int T;
 unsigned p;
 in >> T >> p;
 StirlingNumber sn(p, true, false);
 std::vector<std::pair<unsigned long long, unsigned long long>> qs(T);
 in >> qs;
 std::vector<unsigned> ans(T);
 for(int i= 0; i < T; ++i) ans[i]= sn.S1(qs[i].first, qs[i].second);
 out.print_lines(ans);
}
