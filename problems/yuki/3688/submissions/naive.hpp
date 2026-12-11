#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// lib-neo.hpp と比べる遅い版。同じ h(d) = d Σ_{e|d} e μ(e) を、μ の線形篩と約数の和のゼータで作り、
// 商の区間でまとめずに d = 1..min(N, M) を 1 つずつ回る。998244353 で割った余りを返す。
namespace yuki3688_naive_internal {
using u64 = unsigned long long;
using i64 = long long;
constexpr u64 MOD = 998244353;

// μ(0..N) と 2 以上の素数の列。
inline std::vector<int> mobius_table_int(int N, std::vector<int> &primes) {
  std::vector<int> mu(N + 1);
  std::vector<char> comp(N + 1, 0);
  if (N >= 1) mu[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back(i), mu[i] = -1;
    for (int p : primes) {
      const long long v = (long long)i * p;
      if (v > N) break;
      comp[v] = 1;
      if (i % p == 0) {
        mu[v] = 0;
        break;
      }
      mu[v] = -mu[i];
    }
  }
  return mu;
}

inline u64 tri_mod(u64 x) { return (x * (x + 1) / 2) % MOD; }
}  // namespace yuki3688_naive_internal

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace yuki3688_naive_internal;
  const u64 L = std::min(n, m);

  std::vector<int> primes;
  std::vector<int> g = mobius_table_int((int)L, primes);
  for (u64 e = 1; e <= L; ++e) g[e] = (int)((i64)e * g[e]);  // g[e] = e μ(e)
  // 約数の和のゼータ: g[n] = Σ_{e | n} e μ(e)
  for (int p : primes)
    for (u64 j = 1; j <= L / (u64)p; ++j) g[j * p] += g[j];

  // g を h(d) = d Σ_{e | d} e μ(e) (mod MOD) に置き換える。g[d] は負にもなる。
  for (u64 d = 1; d <= L; ++d) {
    i64 v = (i64)d * (i64)g[d] % (i64)MOD;  // MOD が u64 なので、割る側も i64 に直す
    if (v < 0) v += (i64)MOD;
    g[d] = (int)v;
  }

  u64 ans = 0;
  for (u64 d = 1; d <= L; ++d) {
    const u64 qn = n / d, qm = m / d;
    ans = (ans + (u64)g[d] * tri_mod(qn) % MOD * tri_mod(qm)) % MOD;
  }
  return ans;
}
