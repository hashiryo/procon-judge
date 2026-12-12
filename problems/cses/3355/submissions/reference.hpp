#pragma once
#include <array>
#include <cmath>
#include <vector>

// 比べ相手の参照実装。ライブラリは読まない。
// 1. n から a^2 を引いた残りが 3 つの平方の和になる最小の a を選ぶ
//    (3 平方定理: 4^k (8m+7) の形の数だけが 3 つの平方の和にならない)。
//    n = 4^k (8m+7) なら a = 2^(k+1) で残りが 4^k (8m+3) になり、条件から外れる。
// 2. 残り s を b^2 + c^2 + d^2 に、b と c の全探索、d の平方数判定で分ける。
namespace cses3355_ref {
using u64 = unsigned long long;

inline u64 isqrt(u64 x) {
  u64 r = (u64)std::sqrt((double)x);
  while ((r + 1) * (r + 1) <= x) ++r;
  while (r * r > x) --r;
  return r;
}

inline bool three_square_forbidden(u64 n) {
  if (n == 0) return false;  // 0 = 0^2 + 0^2 + 0^2 なので表せる
  while (n % 4 == 0) n /= 4;
  return n % 8 == 7;
}
}  // namespace cses3355_ref

inline std::vector<std::array<unsigned, 4>> run(const std::vector<unsigned>& ns) {
  using namespace cses3355_ref;
  std::vector<std::array<unsigned, 4>> out;
  out.reserve(ns.size());
  for (u64 n : ns) {
    std::array<unsigned, 4> ans{0, 0, 0, 0};
    u64 a = 0;
    while (three_square_forbidden(n - a * a)) ++a;
    const u64 s = n - a * a;
    bool found = false;
    for (u64 b = 0; b * b <= s && !found; ++b)
      for (u64 c = 0; b * b + c * c <= s && !found; ++c) {
        const u64 rem = s - b * b - c * c;
        const u64 d = isqrt(rem);
        if (d * d == rem) {
          ans = {static_cast<unsigned>(a), static_cast<unsigned>(b), static_cast<unsigned>(c),
                 static_cast<unsigned>(d)};
          found = true;
        }
      }
    out.push_back(ans);
  }
  return out;
}
