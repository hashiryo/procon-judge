#pragma once
#include <utility>
#include <vector>

// 期待出力を作る参照実装 (ライブラリを読まない)。M を試し割りで素因数分解し、
// 指数 e ごとに C(N + e - 1, e) を、分子 (N)(N+1)...(N+e-1) と分母 e! から
// フェルマーの小定理の逆元で出す。10^9+7 は素数で、N + e - 1 < 10^5 + 30 < 10^9+7。
namespace atcoder_abc110_d_reference {
constexpr long long MOD = 1000000007;

inline long long pow_mod(long long a, long long e) {
  long long r = 1;
  for (a %= MOD; e; e >>= 1, a = a * a % MOD)
    if (e & 1) r = r * a % MOD;
  return r;
}
}  // namespace atcoder_abc110_d_reference

inline long long run(int n, long long m) {
  using namespace atcoder_abc110_d_reference;
  std::vector<std::pair<long long, int>> f;
  long long x = m;
  for (long long p = 2; p * p <= x; ++p) {
    if (x % p) continue;
    int e = 0;
    for (; x % p == 0; x /= p) ++e;
    f.emplace_back(p, e);
  }
  if (x > 1) f.emplace_back(x, 1);
  long long ans = 1;
  for (auto [p, e] : f) {
    long long num = 1, den = 1;
    for (int i = 1; i <= e; ++i) {
      num = num * ((n - 1 + i) % MOD) % MOD;
      den = den * i % MOD;
    }
    ans = ans * num % MOD * pow_mod(den, MOD - 2) % MOD;
  }
  return ans;
}
