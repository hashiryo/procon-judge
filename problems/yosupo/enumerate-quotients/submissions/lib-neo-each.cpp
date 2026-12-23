// 区間の組の配列を作らず、for_each_quotient で商だけを受け取って並べる版。
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/isqrt.hpp"
#include "neo/base/core/nt/quotient.hpp"

signed main() {
 Scanner in;
 PrinterSimd out;
 unsigned long long N;
 in >> N;
 std::vector<unsigned long long> q;
 q.reserve(2 * isqrt_internal::isqrt(N) + 1);
 for_each_quotient(N, [&](unsigned long long v, unsigned long long, unsigned long long) { q.push_back(v); });
 out.print(q.size());
 out.print(q);
}
