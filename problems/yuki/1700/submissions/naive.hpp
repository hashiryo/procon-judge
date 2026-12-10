#pragma once
#include <vector>
// 比べ相手の素直な実装。二分探索で floor(sqrt(n)) を出す。真ん中の 2 乗は 128 bit で比べる。
// 1 件あたり 32 回の 128 bit の掛け算で、kth_root の浮動小数点と表の道より遅い。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  std::vector<unsigned long long> r;
  r.reserve(ns.size());
  for (auto n : ns) {
    unsigned long long lo = 0, hi = 1ull << 32;  // lo^2 <= n < hi^2
    while (hi - lo > 1) {
      const unsigned long long mid = lo + (hi - lo) / 2;
      if ((unsigned __int128)mid * mid <= n) lo = mid;
      else hi = mid;
    }
    r.push_back(lo);
  }
  return r;
}
