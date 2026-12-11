#pragma once
#include <cstddef>
#include <vector>

// lib-neo.hpp と比べる遅い版。各 A_i の約数を最小素因数の表から列挙して
// cnt[d] = #{i | d は A_i を割る} を数え、メビウス関数 μ の表を使って
// f[k] = Σ_{j >= 1} μ(j) (2^{cnt[k j]} - 1) で反転する (mod 998244353)。
namespace yuki2211_naive_internal {
using u64 = unsigned long long;
constexpr u64 MOD = 998244353;

inline std::vector<int> smallest_prime_factor(int N) {
  std::vector<int> spf((std::size_t)N + 1, 0);
  for (int i = 2; i <= N; ++i) {
    if (spf[i]) continue;
    for (int j = i; j <= N; j += i)
      if (!spf[j]) spf[j] = i;
  }
  return spf;
}

inline std::vector<int> mobius_table_int(int N) {
  std::vector<int> mu((std::size_t)N + 1), primes;
  std::vector<char> comp((std::size_t)N + 1, 0);
  if (N >= 1) mu[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back(i), mu[i] = -1;
    for (int p : primes) {
      const long long v = (long long)i * p;
      if (v > N) break;
      comp[v] = 1;
      if (i % p == 0) break;
      mu[v] = -mu[i];
    }
  }
  return mu;
}
}  // namespace yuki2211_naive_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned int> &a, unsigned long long m) {
  using namespace yuki2211_naive_internal;
  const int M = (int)m;
  const std::vector<int> spf = smallest_prime_factor(M);
  std::vector<int> cnt((std::size_t)M + 1, 0);
  for (unsigned x : a) {
    std::vector<int> divs = {1};
    for (int t = (int)x; t > 1;) {
      const int p = spf[t];
      int e = 0;
      while (t % p == 0) t /= p, ++e;
      const std::size_t sz = divs.size();
      int pe = p;
      for (int k = 1; k <= e; ++k) {
        for (std::size_t i = 0; i < sz; ++i) divs.push_back(divs[i] * pe);
        pe *= p;
      }
    }
    for (int d : divs) ++cnt[d];
  }

  std::vector<u64> pow2(a.size() + 1);
  pow2[0] = 1;
  for (std::size_t i = 1; i < pow2.size(); ++i) pow2[i] = pow2[i - 1] * 2 % MOD;

  const std::vector<int> mu = mobius_table_int(M);
  std::vector<u64> res((std::size_t)M);
  for (int k = 1; k <= M; ++k) {
    u64 s = 0;
    for (int j = 1; (long long)k * j <= M; ++j) {
      const int mj = mu[j];
      if (!mj) continue;
      const u64 v = (pow2[cnt[k * j]] + MOD - 1) % MOD;
      s += mj > 0 ? v : MOD - v;
      if (s >= MOD) s -= MOD;
    }
    res[(std::size_t)k - 1] = s;
  }
  return res;
}
