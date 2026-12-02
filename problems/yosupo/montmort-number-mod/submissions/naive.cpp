#include "pj.hpp"
// 愚直解: 撹乱順列の数 a_k は a_1 = 0、a_k = k * a_{k-1} + (-1)^k で 1 項ずつ作れる。
// Library Checker の sol/correct.cpp (enumerative_combinatorics/montmort_number_mod) と同じ
// 漸化式を、そのまま 1 度の走査で書いた。法 M は素数とは限らないので、割り算は使わない。
signed main() {
  int n;
  unsigned m;
  must_scan(scanf("%d %u", &n, &m), 2);
  vector<u32> ans(n);
  unsigned long long res = 0;  // a_1
  long long op = 1;            // (-1)^k の符号
  for (int k = 2; k <= n + 1; ++k) {
    ans[k - 2] = (u32)res;
    res = (res * (unsigned long long)k + (unsigned long long)op) % m;
    op = -op;
  }
  print_all(ans, ' ');
}
