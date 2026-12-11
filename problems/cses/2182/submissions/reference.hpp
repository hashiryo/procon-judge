#pragma once
#include <array>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// N = ∏ x_i^{k_i} について
//   約数の個数 = ∏ (k_i + 1)
//   約数の総和 = ∏ (x_i^{k_i+1} - 1) / (x_i - 1)
//   約数の総積 = N^{c/2} (c = ∏(k_i+1) が偶数)、 (∏ x_i^{k_i/2})^{c} (c が奇数)
// を mod P (P = 10^9+7) で出す。約数の総積の指数は P-1 で落とす (N は P と互いに素)。
namespace cses2182_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline constexpr u64 MOD = 1000000007ull;

inline u64 pow_mod(u64 a, u64 e) {
  u64 r = 1, b = a % MOD;
  for (; e; e >>= 1, b = (u64)((u128)b * b % MOD))
    if (e & 1) r = (u64)((u128)r * b % MOD);
  return r;
}
}  // namespace cses2182_ref

inline std::array<unsigned long long, 3> run(const std::vector<unsigned long long> &xs,
                                             const std::vector<unsigned long long> &ks) {
  using namespace cses2182_ref;
  const u64 PM = MOD - 1;  // 指数を落とす法 (N は P と互いに素なのでフェルマー)
  u64 count = 1, sum = 1, prod_base = 1, c_even = 1, c_odd = 1, nmod = 1;
  for (std::size_t i = 0; i < xs.size(); ++i) {
    const u64 x = xs[i], k = ks[i];
    count = (u64)((u128)count * ((k + 1) % MOD) % MOD);
    const u64 pk1 = pow_mod(x, k + 1);
    const u64 geom = (pk1 + MOD - 1) % MOD;  // x^{k+1} - 1
    sum = (u64)((u128)sum * geom % MOD * pow_mod(x - 1, MOD - 2) % MOD);
    nmod = (u64)((u128)nmod * pow_mod(x, k) % MOD);
    prod_base = (u64)((u128)prod_base * pow_mod(x, k / 2) % MOD);
    c_even = (u64)((u128)c_even * ((k + 1) % (2 * PM)) % (2 * PM));
    c_odd = (u64)((u128)c_odd * ((k + 1) % PM) % PM);
  }
  u64 prod;
  if (c_even % 2 == 0) prod = pow_mod(nmod, c_even / 2);  // c/2 mod (P-1)
  else prod = pow_mod(prod_base, c_odd);                  // c mod (P-1)
  return {count, sum, prod};
}
