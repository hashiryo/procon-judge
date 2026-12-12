#pragma once
#include <optional>
#include <vector>

// pj testdata crosscheck の愚直解。最小公倍数まで x を 1 つずつ試して、すべての合同式を
// 満たす最小の x を返す。小さい種 (seed 1000 以上、lcm は 10^6 以下) だけで使う。
// lcm が 10^6 を超えるときは、確かめずに std::nullopt を返す (本番のケースには使わない)。
namespace luogu_p4777_brute {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace luogu_p4777_brute

inline std::optional<unsigned long long> run(const std::vector<unsigned long long> &a,
                                             const std::vector<unsigned long long> &b) {
  using namespace luogu_p4777_brute;
  constexpr u64 LIMIT = 1000000;
  u64 lcm = 1;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const u128 next = (u128)(lcm / gcd_u64(lcm, a[i])) * a[i];
    if (next > LIMIT) return std::nullopt;
    lcm = (u64)next;
  }
  for (u64 x = 0; x < lcm; ++x) {
    bool ok = true;
    for (std::size_t i = 0; i < a.size() && ok; ++i) ok = x % a[i] == b[i] % a[i];
    if (ok) return x;
  }
  return std::nullopt;
}
