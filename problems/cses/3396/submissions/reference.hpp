#pragma once
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// √(10^12) = 10^6 までの素数をエラトステネスの篩で作り、n + 1 から順に、
// その素数のどれでも割り切れない数を探す (試し割り)。10^12 付近の素数の間隔は
// 平均 ln(10^12) = 27.6 ほどで、素数そのものに当たるまで数百回で済む。
namespace cses3396_ref {
using u64 = unsigned long long;

inline std::vector<unsigned> primes_upto(unsigned lim) {
  std::vector<bool> composite((std::size_t)lim + 1, false);
  std::vector<unsigned> ps;
  for (unsigned i = 2; i <= lim; ++i) {
    if (composite[i]) continue;
    ps.push_back(i);
    for (u64 j = (u64)i * i; j <= lim; j += i) composite[(std::size_t)j] = true;
  }
  return ps;
}

inline bool is_prime_by(u64 x, const std::vector<unsigned> &ps) {
  for (unsigned p : ps) {
    if ((u64)p * p > x) return true;
    if (x % p == 0) return x == p;
  }
  return true;
}

inline u64 next_prime(u64 n, const std::vector<unsigned> &ps) {
  for (u64 x = n + 1;; ++x)
    if (is_prime_by(x, ps)) return x;
}
}  // namespace cses3396_ref

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace cses3396_ref;
  const std::vector<unsigned> ps = primes_upto(1000000);
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(next_prime(n, ps));
  return res;
}
