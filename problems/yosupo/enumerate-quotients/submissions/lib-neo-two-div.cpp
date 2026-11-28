// 区間 1 つあたり整数の割り算を 2 回使う前の版 (核は problems/_shared/nt/quotient_two_div.hpp)。
// neo の quotient.hpp が 1 回ずつ割る形に替えたので、書き比べの記録として残す。
#include <iostream>
#include "_shared/nt/quotient_two_div.hpp"

signed main() {
 std::cin.tie(nullptr);
 std::ios::sync_with_stdio(false);
 unsigned long long N;
 std::cin >> N;
 auto ans= enumerate_quotients_two_div(N);
 const int k= ans.size();
 std::cout << k << '\n';
 for(int i= 0; i < k; ++i) std::cout << std::get<0>(ans[i]) << " \n"[i == k - 1];
}
