#include "neo/algo/compute/nt/BinomialCoefficient.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"

int main() {
 ScannerSimd in;
 PrinterSimd out;
 int T, m;
 in >> T >> m;
 const BinomialCoefficient binom(m);
 std::vector<std::pair<long long, long long>> qs(T);
 in >> qs;
 std::vector<int> ans(T);
 for(int i= 0; i < T; ++i) ans[i]= binom.nCr(qs[i].first, qs[i].second);
 out.print_lines(ans);
}
