#pragma once
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/pow_table.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の pow_table と for_each_quotient で解く提出。
// 約数を d の側から数えて Σ_{i<=n} σ_k(i) = Σ_{d<=n} d^k ⌊n/d⌋ とし、d^k の表を pow_table で作って
// 累積和に直し、⌊n/d⌋ が変わらない区間ごとに Σ d^k をまとめて掛ける。表は ZMod<10^9+7> で持つ。
// pow_table の ZMod の道は、√n 以下の素数で篩って合成数の d^k を前の欄から配り、最初の区画 (2 以上
// 2 + 2^15 未満) の素数は Z::pow (Barrett) で求め、2 番目以降の区画の素数は Montgomery と AVX2 で求める。
// for_each_quotient は区間の数が 2√n 個ほどなので、最後の積と和は軽い。
inline unsigned long long run(unsigned long long n, unsigned long long k) {
  using Mint = ZMod<1000000007>;
  if (n == 0) return 0;
  const int N = (int)n;
  std::vector<Mint> s = pow_table<Mint>(N, k);
  for (int d = 1; d <= N; ++d) s[d] += s[d - 1];
  Mint ans = 0;
  for_each_quotient(n, [&](unsigned long long q, unsigned long long l, unsigned long long r) {
    ans += Mint(q) * (s[r] - s[l]);
  });
  return ans.val();
}
