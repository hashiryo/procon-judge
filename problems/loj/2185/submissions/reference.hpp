#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// LOJ 2185 (SDOI2015 の約数の個数の和) の自己完結の参照実装。
// Σ_{i≤N} Σ_{j≤M} d(i·j) = Σ_{k≤min(N,M)} μ(k)·D(⌊N/k⌋)·D(⌊M/k⌋) を使う (D(x) = Σ_{i≤x} d(i))。
// k は ⌊N/k⌋ と ⌊M/k⌋ が両方変わらない区間にまとめる (1 問あたり O(√N + √M) の区間)。
// μ の累積和 M と D は、問いの最大の値まで篩で前計算する (O(L log L))。
namespace loj2185_internal {
using u64 = unsigned long long;
using i64 = long long;

// M[x] = Σ_{k≤x} μ(k)。 x = 0..L。
inline std::vector<int> mertens_table(unsigned L) {
  std::vector<int> mu(L + 1, 0);
  mu[1] = 1;
  std::vector<int> primes;
  std::vector<char> comp(L + 1, 0);
  for (unsigned i = 2; i <= L; ++i) {
    if (!comp[i]) primes.push_back((int)i), mu[i] = -1;
    for (int p : primes) {
      if ((u64)i * (unsigned)p > L) break;
      comp[i * p] = 1;
      if (i % (unsigned)p == 0) {
        mu[i * p] = 0;
        break;
      }
      mu[i * p] = -mu[i];
    }
  }
  for (unsigned i = 1; i <= L; ++i) mu[i] += mu[i - 1];
  return mu;
}
}  // namespace loj2185_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ms) {
  using namespace loj2185_internal;
  u64 L = 1;
  for (auto v : ns) L = v > L ? v : L;
  for (auto v : ms) L = v > L ? v : L;
  const auto M = mertens_table((unsigned)L);
  std::vector<u64> D(L + 1, 0);
  for (u64 i = 1; i <= L; ++i)
    for (u64 j = i; j <= L; j += i) ++D[j];
  for (u64 i = 1; i <= L; ++i) D[i] += D[i - 1];

  std::vector<u64> r(ns.size());
  for (std::size_t t = 0; t < ns.size(); ++t) {
    const u64 N = ns[t], Mm = ms[t], lim = N < Mm ? N : Mm;
    u64 ans = 0, i = 1;
    while (i <= lim) {
      const u64 qn = N / i, qm = Mm / i;
      u64 j = N / qn;
      if (Mm / qm < j) j = Mm / qm;
      if (lim < j) j = lim;
      ans += (u64)(i64)(M[j] - M[i - 1]) * D[qn] * D[qm];
      i = j + 1;
    }
    r[t] = ans;
  }
  return r;
}
