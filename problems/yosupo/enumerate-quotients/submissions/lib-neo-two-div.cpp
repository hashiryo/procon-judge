// 区間 1 つあたり整数の割り算を 2 回使う前の版 (核は problems/_shared/nt/quotient_two_div.hpp)。
// neo の quotient.hpp が 1 回ずつ割る形に替えたので、書き比べの記録として残す。
#include "_shared/nt/quotient_two_div.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/Scanner.hpp"

signed main() {
 Scanner in;
 PrinterSimd out;
 unsigned long long N;
 in >> N;
 const auto ans= enumerate_quotients_two_div(N);
 std::vector<unsigned long long> q;
 q.reserve(ans.size());
 for(const auto& e: ans) q.push_back(std::get<0>(e));
 out.print(q.size());
 out.print(q);
}
