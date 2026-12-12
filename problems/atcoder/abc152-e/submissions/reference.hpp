#pragma once
#include <algorithm>
#include <vector>

// 期待出力を作る参照実装 (ライブラリを読まない)。最小素因数の篩 (エラトステネスの篩) を
// 最大の A_i まで作り、各 A_i を割っていって素数ごとの最大の指数を出す。lcm を
// 10^9+7 で作り、Σ lcm / A_i をフェルマーの小定理の逆元で出す。
namespace atcoder_abc152_e_reference {
constexpr long long MOD = 1000000007;

inline long long pow_mod(long long a, long long e) {
  long long r = 1;
  for (a %= MOD; e; e >>= 1, a = a * a % MOD)
    if (e & 1) r = r * a % MOD;
  return r;
}
}  // namespace atcoder_abc152_e_reference

inline long long run(const std::vector<unsigned long long>& a) {
  using namespace atcoder_abc152_e_reference;
  int mxv = 1;
  for (unsigned long long x : a) mxv = std::max(mxv, (int)x);
  std::vector<int> spf(mxv + 1);
  for (int i = 2; i <= mxv; ++i)
    if (!spf[i])
      for (int j = i; j <= mxv; j += i)
        if (!spf[j]) spf[j] = i;
  std::vector<int> mx(mxv + 1);
  for (unsigned long long x : a) {
    int t = (int)x;
    while (t > 1) {
      const int p = spf[t];
      int e = 0;
      for (; t % p == 0; t /= p) ++e;
      if (mx[p] < e) mx[p] = e;
    }
  }
  long long lcm = 1;
  for (int p = 2; p <= mxv; ++p)
    if (mx[p]) lcm = lcm * pow_mod(p, mx[p]) % MOD;
  long long sum = 0;
  for (unsigned long long x : a) sum += pow_mod((long long)x, MOD - 2);
  return lcm * (sum % MOD) % MOD;
}
