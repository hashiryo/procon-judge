#include "pj.hpp"
// 愚直解: 各ケースで Σ_{i=0}^{K} C(N,i) を、階乗表と逆階乗表を使って 1 項ずつ足す。O(TK)。
// Library Checker の sol の naive.cpp
// (enumerative_combinatorics/prefix_sum_of_binomial_coefficient) の写し。
// 変えた所: 入出力を must_scan にした。T か K が大きいケースは 10 秒に収まらず TLE する。
#include <algorithm>
#include <utility>
#include <vector>

constexpr int MOD = 998244353;

int power(int a, int n) {
  int result = 1;
  for (; n; n >>= 1, a = static_cast<long long>(a) * a % MOD) {
    if (n & 1) result = static_cast<long long>(result) * a % MOD;
  }
  return result;
}

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  std::vector<std::pair<int, int>> queries(t);
  int max_n = 0;
  for (auto& [n, k] : queries) {
    must_scan(scanf("%d%d", &n, &k), 2);
    max_n = std::max(max_n, n);
  }
  std::vector<int> fact(max_n + 1, 1), invfact(max_n + 1, 1);
  for (int n = 1; n <= max_n; ++n) fact[n] = static_cast<long long>(fact[n - 1]) * n % MOD;
  invfact[max_n] = power(fact[max_n], MOD - 2);
  for (int n = max_n; n > 0; --n) invfact[n - 1] = static_cast<long long>(invfact[n]) * n % MOD;
  for (auto [n, k] : queries) {
    int answer = 0;
    for (int i = 0; i <= k; ++i) {
      int term = static_cast<long long>(fact[n]) * invfact[i] % MOD * invfact[n - i] % MOD;
      answer += term;
      if (answer >= MOD) answer -= MOD;
    }
    printf("%d\n", answer);
  }
  return 0;
}
