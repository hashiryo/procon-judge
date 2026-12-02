// Library Checker の polynomial/product_of_polynomial_sequence の素朴解。
// sol には correct.cpp しか無いので書いた。多項式を入力の順に 1 本ずつ掛けていく。
// 途中の次数を m とすると 1 本あたり O(m d_i) で、全体は O(D^2) (D = Σ d_i)。
#include "pj.hpp"

int main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  constexpr int MOD = 998244353;
  if (n == 0) {
    puts("1");
    return 0;
  }
  vector<int> acc(1, 1);
  for (int i = 0; i < n; ++i) {
    int d;
    must_scan(scanf("%d", &d), 1);
    vector<int> f(d + 1);
    for (auto &x : f) must_scan(scanf("%d", &x), 1);
    vector<int> nxt(acc.size() + d, 0);
    for (size_t a = 0; a < acc.size(); ++a) {
      if (!acc[a]) continue;
      for (int b = 0; b <= d; ++b) {
        nxt[a + b] = (int)((nxt[a + b] + (long long)acc[a] * f[b]) % MOD);
      }
    }
    acc.swap(nxt);
  }
  print_all(acc, ' ');
}
