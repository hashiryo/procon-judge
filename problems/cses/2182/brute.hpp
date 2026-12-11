#pragma once
#include <array>
#include <cstddef>
#include <vector>

// pj testdata crosscheck の愚直解。素因数分解から約数を全部作って、個数・和・積を数える。
// seed 1000 以上が出す小さい分解 (x <= 1000、k <= 6、n <= 4 で、N <= 10^18、約数は 2401 個まで)
// だけで使う。
namespace cses2182_brute {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline constexpr u64 MOD = 1000000007ull;

inline void gen(const std::vector<u64> &xs, const std::vector<u64> &ks, std::size_t i, u64 cur,
                std::vector<u64> &out) {
  if (i == xs.size()) {
    out.push_back(cur);
    return;
  }
  u64 p = cur;
  for (u64 j = 0; j <= ks[i]; ++j) {
    gen(xs, ks, i + 1, p, out);
    if (j < ks[i]) p *= xs[i];
  }
}
}  // namespace cses2182_brute

inline std::array<unsigned long long, 3> run(const std::vector<unsigned long long> &xs,
                                             const std::vector<unsigned long long> &ks) {
  using namespace cses2182_brute;
  std::vector<u64> ds;
  gen(xs, ks, 0, 1, ds);
  u64 sum = 0, prod = 1;
  for (u64 d : ds) {
    sum = (u64)((sum + d % MOD) % MOD);
    prod = (u64)((u128)prod * (d % MOD) % MOD);
  }
  return {(u64)ds.size() % MOD, sum, prod};
}
