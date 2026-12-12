#pragma once
#include <array>
#include <vector>

// 比べ相手の参照実装。ライブラリは読まない。√(10^13) = 3.2×10^6 までの素数を
// エラトステネスの篩で 1 回作り、k を小さい素数から順に割る。割り切ったあとに残る数は、
// 2 つの因数に分かれるなら小さい方が √k 以下なので、残りが 1 でなければ素数。
namespace loj6303_ref {
using u64 = unsigned long long;

inline std::vector<unsigned> primes_upto(unsigned n) {
  std::vector<bool> comp(n + 1, false);
  std::vector<unsigned> r;
  for (unsigned i = 2; i <= n; ++i) {
    if (comp[i]) continue;
    r.push_back(i);
    for (unsigned long long j = (unsigned long long)i * i; j <= n; j += i) comp[(std::size_t)j] = true;
  }
  return r;
}

inline u64 legendre(u64 n, u64 p) {
  u64 v = 0;
  for (u64 d = p; d <= n;) {
    v += n / d;
    if (d > n / p) break;
    d *= p;
  }
  return v;
}

inline u64 solve(u64 n, u64 k, const std::vector<unsigned>& primes) {
  u64 x = ~0ull;
  for (unsigned p : primes) {
    if ((u64)p * p > k) break;
    if (k % p) continue;
    int e = 0;
    while (k % p == 0) k /= p, ++e;
    const u64 v = legendre(n, p) / (u64)e;
    if (v < x) x = v;
  }
  if (k > 1) {
    const u64 v = legendre(n, k);  // 残りは素数
    if (v < x) x = v;
  }
  return x;
}
}  // namespace loj6303_ref

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  using namespace loj6303_ref;
  const std::vector<unsigned> primes = primes_upto(3200000);
  std::vector<unsigned long long> out;
  out.reserve(qs.size());
  for (const auto& e : qs) out.push_back(solve(e[0], e[1], primes));
  return out;
}
