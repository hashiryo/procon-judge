#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/nt/quotient.hpp"

signed main() {
 Scanner in;
 PrinterSimd out;
 unsigned long long N;
 in >> N;
 const auto ans= enumerate_quotients(N);
 std::vector<unsigned long long> q;
 q.reserve(ans.size());
 for(const auto& e: ans) q.push_back(std::get<0>(e));
 out.print(q.size());
 out.print(q);
}
