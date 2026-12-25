// 商を桁数ごとに固定の幅で書く版。
// 値は for_each_quotient_value で商だけを受け取り、桁数 D の帯ごとに put_fixed<D> で書く。
// 1..floor(sqrt N) の連続した値は put_consecutive で 1000 個のまとまりから表を写す。
#include <algorithm>
#include "neo/base/core/io/PrinterFixed.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/isqrt.hpp"
#include "neo/base/core/nt/quotient.hpp"
namespace {
using u64= unsigned long long;
// 値が limit 以上の商の順位 (値は 1..s と floor(N/d) (d = 1..m) からなる)。
u64 count_below(u64 N, u64 s, u64 m, u64 limit) {
 return limit <= s ? limit - 1 : s + m - N / limit;
}
template <int D> void write_band(PrinterFixed& out, u64 N, u64 s, u64 first, u64 last) {
 const u64 prefix_end= std::min(last, s);
 if(first < prefix_end) out.put_consecutive<D>(first + 1, prefix_end - first, ' ');
 if(last > s) for_each_quotient_value(N, std::max(first, s), last, [&](u64 v) { out.put_fixed<D>(v, ' '); });
}
template <int D> void write_bands(PrinterFixed& out, u64 N, u64 s, u64 m, const u64* pw, int digits) {
 const u64 first= count_below(N, s, m, pw[D - 1]), last= count_below(N, s, m, pw[D]);
 if(first < last) write_band<D>(out, N, s, first, last);
 if constexpr(D < 19) {
  if(D < digits) write_bands<D + 1>(out, N, s, m, pw, digits);
 }
}
}
signed main() {
 Scanner in;
 PrinterFixed out;
 u64 N;
 in >> N;
 if(!N) {
  out << "0\n";
  return 0;
 }
 const u64 s= isqrt_internal::isqrt(N);
 const u64 m= N / (s + 1);
 u64 pw[20];
 pw[0]= 1;
 for(int i= 1; i < 20; ++i) pw[i]= pw[i - 1] * 10;
 int digits= 1;
 while(digits < 19 && pw[digits] <= N) ++digits;
 out << (s + m) << '\n';
 write_bands<1>(out, N, s, m, pw, digits);
 out << '\n';
}
