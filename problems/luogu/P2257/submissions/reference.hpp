#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。gcd(x, y) が素数になる組を包除で直す。
// Σ_{p 素数} Σ_d μ(d) ⌊N/(pd)⌋ ⌊M/(pd)⌋ = Σ_e f(e) ⌊N/e⌋ ⌊M/e⌋、
// f(e) = Σ_{p | e} μ(e/p)。f は線形篩で作った μ から、素数 p と倍数 e = m p について
// f(e) += μ(m) で作る (O(L log log L))。f の累積和を取り、⌊N/d⌋ と ⌊M/d⌋ が
// 両方変わらない区間ごとにまとめる。
namespace luogu_p2257_internal {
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
}  // namespace luogu_p2257_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ms) {
  using namespace luogu_p2257_internal;
  u64 L = 1;
  for (auto v : ns) L = std::max(L, v);
  for (auto v : ms) L = std::max(L, v);

  std::vector<int> primes;
  const std::vector<int> mu = mobius_table_int((int)L, primes);
  std::vector<int> f(L + 1, 0);
  for (int p : primes)
    for (u64 m = 1; m <= L / p; ++m) f[m * p] += mu[m];
  for (u64 i = 1; i <= L; ++i) f[i] += f[i - 1];

  std::vector<u64> res(ns.size());
  for (std::size_t t = 0; t < ns.size(); ++t) {
    const u64 N = ns[t], M = ms[t], lim = std::min(N, M);
    i64 ans = 0;
    for (u64 l = 1, r; l <= lim; l = r + 1) {
      const u64 qn = N / l, qm = M / l;
      r = std::min(N / qn, M / qm);
      ans += (i64)(f[r] - f[l - 1]) * (i64)(qn * qm);
    }
    res[t] = (u64)ans;
  }
  return res;
}
