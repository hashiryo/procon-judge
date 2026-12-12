#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// √(最大の n) 以下の素数をエラトステネスの篩で作り、各組の [m, n] を区間篩で篩う。
// 区間の幅は 10^5 までなので、各組は 10^5 個のフラグと √n 以下の素数で足りる。
namespace spoj_prime1_ref {
using u64 = unsigned long long;

inline unsigned isqrt(unsigned n) {
  u64 r = (u64)std::sqrt((double)n);
  while (r * r > n) --r;
  while ((r + 1) * (r + 1) <= n) ++r;
  return (unsigned)r;
}

inline std::vector<unsigned> base_primes(unsigned lim) {
  std::vector<bool> composite((std::size_t)lim + 1, false);
  std::vector<unsigned> ps;
  for (unsigned i = 2; i <= lim; ++i) {
    if (composite[i]) continue;
    ps.push_back(i);
    for (u64 j = (u64)i * i; j <= lim; j += i) composite[(std::size_t)j] = true;
  }
  return ps;
}

inline std::vector<unsigned> segment(unsigned m, unsigned n, const std::vector<unsigned> &base) {
  std::vector<unsigned> res;
  const unsigned lo = m < 2 ? 2 : m;
  if (lo > n) return res;
  std::vector<bool> composite((std::size_t)(n - lo) + 1, false);
  for (unsigned p : base) {
    if ((u64)p * p > n) break;
    u64 start = (u64)p * p;
    const u64 first = ((u64)lo + p - 1) / p * p;
    if (first > start) start = first;
    for (u64 x = start; x <= n; x += p) composite[(std::size_t)(x - lo)] = true;
  }
  res.reserve((std::size_t)(n - lo) / 8 + 8);
  for (unsigned x = lo; x <= n; ++x)
    if (!composite[x - lo]) res.push_back(x);
  return res;
}
}  // namespace spoj_prime1_ref

inline std::vector<std::vector<unsigned>> run(const std::vector<std::array<unsigned, 2>> &qs) {
  using namespace spoj_prime1_ref;
  unsigned mx = 1;
  for (const auto &q : qs) mx = std::max(mx, q[1]);
  const std::vector<unsigned> base = base_primes(isqrt(mx));
  std::vector<std::vector<unsigned>> res;
  res.reserve(qs.size());
  for (const auto &q : qs) res.push_back(segment(q[0], q[1], base));
  return res;
}
