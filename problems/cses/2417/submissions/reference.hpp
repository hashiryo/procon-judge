#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。μ の線形篩と倍数のゼータを使う。
// cnt[d] = #{i | d が a_i を割る} を倍数のゼータで作ると、互いに素な組の数は
// Σ_d μ(d) C(cnt[d], 2) になる (gcd(a_i, a_j) = 1 の指示関数を包除で開く)。
namespace cses2417_internal {
using u64 = unsigned long long;
using i64 = long long;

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
}  // namespace cses2417_internal

inline unsigned long long run(const std::vector<unsigned int> &a) {
  using namespace cses2417_internal;
  unsigned M = 1;
  for (auto x : a) M = std::max(M, x);

  std::vector<int> cnt((std::size_t)M + 1, 0);
  for (auto x : a) ++cnt[x];

  std::vector<int> primes;
  const std::vector<int> mu = mobius_table_int((int)M, primes);
  for (int p : primes)
    for (unsigned j = M / (unsigned)p; j >= 1; --j) cnt[j] += cnt[j * p];

  i64 ans = 0;
  for (unsigned d = 1; d <= M; ++d) ans += (i64)mu[d] * cnt[d] * (cnt[d] - 1) / 2;
  return (u64)ans;
}
