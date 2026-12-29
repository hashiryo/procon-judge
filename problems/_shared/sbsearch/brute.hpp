#pragma once
#include <array>
#include <numeric>
// sb_search の愚直解。n が小さいときに、分子と分母がどちらも n 以下の既約分数を全部調べて返す。
// pred(a, b) は a/b が境目以下なら真。返すのは {a, b, c, d} (sb_search と同じ形)。
// n が大きいと O(n^2) で終わらないので、小さい n の突き合わせにだけ使う。
template <class Pred>
inline std::array<unsigned long long, 4> sb_search_brute(unsigned long long n, const Pred& pred) {
  using u64 = unsigned long long;
  using u128 = __uint128_t;
  u64 la = 0, lb = 1, ra = 1, rb = 0;
  bool has_l = false, has_r = false;
  for (u64 b = 1; b <= n; ++b)
    for (u64 a = 1; a <= n; ++a) {
      if (std::gcd(a, b) != 1) continue;
      if (pred(a, b)) {
        if (!has_l || (u128)a * lb > (u128)la * b) la = a, lb = b, has_l = true;
      } else {
        if (!has_r || (u128)a * rb < (u128)ra * b) ra = a, rb = b, has_r = true;
      }
    }
  return {la, lb, ra, rb};
}
