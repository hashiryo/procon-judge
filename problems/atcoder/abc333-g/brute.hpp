#pragma once
// 愚直解。0/1 と、1 <= p <= q <= N の既約分数を全部調べ、|r - p/q| が最小のものを返す。
// 等距離なら小さい分数を返す。N が大きいと O(N^2) で終わらないので、N <= 2000 の小さい入力だけで使う。
// N > 2000 の入力では答えを作らず (0, 0) を返す。
#include <numeric>
#include "common.hpp"

struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }

  void run() {
    if (n > 2000) {
      ans = {0, 0};
      return;
    }
    unsigned long long bp = 0, bq = 1;
    const auto diff = [&](unsigned long long p, unsigned long long q) {
      const u128 x = (u128)R * q, y = (u128)S * p;
      return x >= y ? x - y : y - x;
    };
    const u128 dbest0 = diff(bp, bq);
    // 距離は |R q - S p| / (S q) なので、q を掛けて比べる。等しければ小さい分数を選ぶ。
    auto better = [&](unsigned long long p, unsigned long long q, u128 dbest) {
      const u128 d = diff(p, q);
      const u128 l = d * bq, r = dbest * q;
      if (l != r) return l < r;
      return (u128)p * bq < (u128)bp * q;
    };
    u128 dbest = dbest0;
    for (unsigned long long q = 1; q <= n; ++q)
      for (unsigned long long p = 0; p <= q; ++p) {
        if (std::gcd(p, q) != 1) continue;
        if (better(p, q, dbest)) bp = p, bq = q, dbest = diff(bp, bq);
      }
    ans = {bp, bq};
  }

  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
