#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の mobius_table で LOJ 2185 を解く提出。
// Σ_{i≤N} Σ_{j≤M} d(i·j) = Σ_{k≤min(N,M)} μ(k)·D(⌊N/k⌋)·D(⌊M/k⌋) を、k の商の区間ごとにまとめる。
// D(x) = Σ_{i≤x} d(i) は約数篩で前計算する。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ms) {
  using u64 = unsigned long long;
  using i64 = long long;
  u64 L = 1;
  for (auto v : ns) L = v > L ? v : L;
  for (auto v : ms) L = v > L ? v : L;
  auto M = mobius_table<int>((int)L);
  for (u64 i = 1; i <= L; ++i) M[i] += M[i - 1];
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
