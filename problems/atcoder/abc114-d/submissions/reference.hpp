#pragma once
#include <vector>

// 期待出力を作る参照実装 (ライブラリを読まない)。N 以下の素数を試し割りで作り、
// N! の素数 p の指数を、1 から N までの数のうち p で割り切れる回数を 1 つずつ数えて出す
// (Legendre の式は使わない)。75 個の約数を持つ形は p^74、p^24 q^2、p^14 q^4、p^4 q^4 r^2
// の 4 つなので、指数が 2、4、14、24、74 以上の素数の個数から数える。
inline long long run(int n) {
  std::vector<int> ps;
  for (int p = 2; p <= n; ++p) {
    bool pr = true;
    for (int d = 2; d * d <= p; ++d)
      if (p % d == 0) pr = false;
    if (pr) ps.push_back(p);
  }
  long long c2 = 0, c4 = 0, c14 = 0, c24 = 0, c74 = 0;
  for (int p : ps) {
    int e = 0;
    for (int i = p; i <= n; i += p) {
      int t = i;
      while (t % p == 0) ++e, t /= p;
    }
    c2 += e >= 2, c4 += e >= 4, c14 += e >= 14, c24 += e >= 24, c74 += e >= 74;
  }
  return c74 + c24 * (c2 - 1) + c14 * (c4 - 1) + c4 * (c4 - 1) / 2 * (c2 - 2);
}
