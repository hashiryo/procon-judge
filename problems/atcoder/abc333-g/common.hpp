#pragma once
#include <array>
#include <string>
#include <utility>
// 問題共通の部品。r は 0 < r < 1 の十進の文字列 (小数点以下 18 桁まで) で、r = R/S として扱う。
using u128 = __uint128_t;

// 文字列 r を R/S にする (S = 10^(小数点以下の桁数)、R < S <= 10^18)。
inline void parse_decimal(const std::string &r, unsigned long long &R, unsigned long long &S) {
  unsigned long long num = 0, den = 1;
  bool frac = false;
  for (const char ch : r) {
    if (ch == '.') {
      frac = true;
      continue;
    }
    num = num * 10 + (unsigned long long)(ch - '0');
    if (frac) den *= 10;
  }
  R = num, S = den;
}

// sb_search に渡す述語。a/b <= r なら真。
struct SbPred {
  unsigned long long R, S;
  bool operator()(unsigned long long a, unsigned long long b) const {
    return (u128)a * S <= (u128)b * R;
  }
};

// sb_search の答え {a, b, c, d} (a/b は r 以下で最大、c/d は r より大で最小) から、r に近いほうを返す。
// 等距離なら小さい分数 (a/b) を返す。c/d が 1/0 のときは a/b を返す。
inline std::pair<unsigned long long, unsigned long long> nearest_of(
    unsigned long long R, unsigned long long S, const std::array<unsigned long long, 4> &res) {
  const unsigned long long a = res[0], b = res[1], c = res[2], d = res[3];
  if (d == 0) return {a, b};
  const u128 rb = (u128)R * b, sa = (u128)S * a;
  const u128 sc = (u128)S * c, rd = (u128)R * d;
  const u128 dl = (rb >= sa ? rb - sa : sa - rb) * d;
  const u128 du = (sc >= rd ? sc - rd : rd - sc) * b;
  if (dl <= du) return {a, b};
  return {c, d};
}
