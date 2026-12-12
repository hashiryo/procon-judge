#pragma once

// 期待出力を作る参照実装 (ライブラリを読まない)。2^n を二分の累乗で、C(n, k) を
// Π_{i=0}^{k-1} (n - i) / k! を計算してフェルマーの小定理の逆元で割って出す。
namespace atcoder_abc156_d_reference {
constexpr long long MOD = 1000000007;

inline long long pow_mod(long long a, long long e) {
  long long r = 1;
  for (a %= MOD; e; e >>= 1, a = a * a % MOD)
    if (e & 1) r = r * a % MOD;
  return r;
}

inline long long comb(long long n, long long k) {
  if (k < 0 || n < k) return 0;
  long long num = 1, den = 1;
  for (long long i = 0; i < k; ++i) num = num * ((n - i) % MOD) % MOD;
  for (long long i = 1; i <= k; ++i) den = den * (i % MOD) % MOD;
  return num * pow_mod(den, MOD - 2) % MOD;
}
}  // namespace atcoder_abc156_d_reference

inline long long run(long long n, long long a, long long b) {
  using namespace atcoder_abc156_d_reference;
  long long ans = (pow_mod(2, n) - 1 - comb(n, a) - comb(n, b)) % MOD;
  if (ans < 0) ans += MOD;
  return ans;
}
