#pragma once
// 参照実装。r = R/S への道を、端 L = a/b (真側、初めは 0/1) と R = c/d (偽側、初めは 1/0) で連の向きごとに進める。
// 進める歩数の上限 T は上限 N から割り算で出し、真側なら (b R - a S)/(c S - d R) 歩、
// 偽側なら (c S - d R - 1)/(b R - a S) 歩まで進める (分母は割り算を使わない別の計算)。
// 途中の積は u128 で計算する。1 <= N < 2^63、R < S <= 10^18。
#include "common.hpp"

struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }

  void run() {
    unsigned long long a = 0, b = 1, c = 1, d = 0;
    while (c <= n - a && d <= n - b) {
      const bool true_side = (u128)(a + c) * S <= (u128)(b + d) * R;
      if (true_side) {
        unsigned long long T = ~0ull;
        if (c) T = (n - a) / c;
        if (d) {
          const unsigned long long v = (n - b) / d;
          if (v < T) T = v;
        }
        const u128 N0 = (u128)b * R - (u128)a * S;
        const u128 D = (u128)c * S - (u128)d * R;
        const u128 tp = N0 / D;
        const unsigned long long t = tp < (u128)T ? (unsigned long long)tp : T;
        a += t * c, b += t * d;
      } else {
        unsigned long long T = ~0ull;
        if (a) T = (n - c) / a;
        if (b) {
          const unsigned long long v = (n - d) / b;
          if (v < T) T = v;
        }
        const u128 N0 = (u128)b * R - (u128)a * S;
        const u128 D = (u128)c * S - (u128)d * R;
        const u128 tp = N0 == 0 ? (u128)T : (D - 1) / N0;
        const unsigned long long t = tp < (u128)T ? (unsigned long long)tp : T;
        c += t * a, d += t * b;
      }
    }
    ans = nearest_of(R, S, {a, b, c, d});
  }

  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
