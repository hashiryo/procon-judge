// Library Checker の enumerative_combinatorics/stirling_number_of_the_first_kind_fixed_k の素朴解。
// sol には correct.cpp しか無いので書いた。符号付き第 1 種スターリング数の漸化式
//   s(n, k) = s(n-1, k-1) - (n-1) s(n-1, k)
// を k を K までに切って 1 行ずつ回す O(NK)。s(n,k) は n < k で 0。
#include "pj.hpp"

int main() {
  int n, k;
  must_scan(scanf("%d %d", &n, &k), 2);
  constexpr int MOD = 998244353;
  vector<int> s(k + 1);
  s[0] = 1;  // s(0, 0)
  vector<int> out;
  out.reserve(n - k + 1);
  for (int i = 0; i <= n; ++i) {
    if (i >= k) out.push_back(s[k]);
    if (i == n) break;
    // s(i+1, j) = s(i, j-1) - i s(i, j)。j を大きい側から直すと s[j-1] が前の行のまま使える。
    for (int j = min(k, i + 1); j >= 1; --j) {
      long long v = s[j - 1] - (long long)i * s[j] % MOD;
      if (v < 0) v += MOD;
      s[j] = (int)v;
    }
    s[0] = 0;
  }
  print_all(out, ' ');
}
