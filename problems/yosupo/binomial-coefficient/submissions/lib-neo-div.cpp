// 二項係数 (合成数 mod) のうち、n / pp と n / q を runtime の 64 bit 割り算のままにした版。
// neo の binomial.hpp が p = 2 のときシフトに替えたのと書き比べる (核は problems/_shared/nt/binomial_div.hpp)。
#include "_shared/nt/binomial_div.hpp"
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
