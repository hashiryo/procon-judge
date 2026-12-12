#pragma once
#include <array>
#include <vector>

// pj testdata crosscheck の愚直解。x = 0 から p - 1 まで 1 つずつ試し、最初に見つかる解
// (いちばん小さい解) を返す。seed 1000 以上が出す、p <= 30000 の小さい入力だけで使う。
inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& e : qs) {
    const unsigned long long n = e[0] % e[1], p = e[1];
    long long ans = -1;
    for (unsigned long long x = 0; x < p; ++x) {
      if ((unsigned __int128)x * x % p == n) {
        ans = (long long)x;
        break;
      }
    }
    r.push_back(ans);
  }
  return r;
}
