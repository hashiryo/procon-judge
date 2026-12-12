#pragma once
#include <array>
#include <vector>
#include "neo/algo/compute/nt/two_squares.hpp"

// n = a^2 + b^2 + c^2 + d^2 の 1 組を返す。
// 3 平方定理で、n - a^2 (a = 0, 1, ...) が 3 平方の和になる最初の a を選び、
// n - a^2 = b^2 + c^2 + d^2 は、b を 0 から動かして two_squares(n - a^2 - b^2) が
// 成功する最初の b で c, d に分ける。Lagrange の定理で必ず見つかる。
namespace cses3355_neolib {
using u32 = unsigned;
using u64 = unsigned long long;
// 4^k (8m + 7) の形か (3 平方の和に表せない数)。
inline bool is_three_squares_impossible(u64 n) {
  while (n % 4 == 0 && n > 0) n /= 4;
  return n % 8 == 7;
}
}  // namespace cses3355_neolib

inline std::vector<std::array<unsigned, 4>> run(const std::vector<unsigned>& ns) {
  using namespace cses3355_neolib;
  std::vector<std::array<unsigned, 4>> out;
  out.reserve(ns.size());
  for (u32 n : ns) {
    std::array<unsigned, 4> ans{0, 0, 0, 0};
    bool done = false;
    for (u64 a = 0; a * a <= n && !done; ++a) {
      const u64 ma = n - a * a;
      if (is_three_squares_impossible(ma)) continue;
      for (u64 b = 0; b * b <= ma; ++b) {
        if (const auto t = two_squares(ma - b * b)) {
          ans = {(unsigned)a, (unsigned)b, (unsigned)(*t).first, (unsigned)(*t).second};
          done = true;
          break;
        }
      }
    }
    out.push_back(ans);
  }
  return out;
}
