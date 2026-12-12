#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include "neo/algo/compute/nt/kth_root.hpp"

// n = a^2 + b^2 + c^2 + d^2 の 1 組を返す。
// max 以下の「2 つの平方の和」の表を 1 回作り (値 -> (c, d) を 16 bit ずつ詰める)、
// 各 n では a <= b の組を回して n - a^2 - b^2 をその表で引く。Lagrange の定理で必ず見つかる。
namespace cses3355_neolib {
using u32 = unsigned;
using u64 = unsigned long long;
constexpr u32 UNSET = ~0u;
}  // namespace cses3355_neolib

inline std::vector<std::array<unsigned, 4>> run(const std::vector<unsigned>& ns) {
  using namespace cses3355_neolib;
  unsigned mx = 0;
  for (auto x : ns) mx = std::max(mx, x);
  std::vector<u32> two((std::size_t)mx + 1, UNSET);
  for (u32 a = 0; (u64)a * a <= mx; ++a) {
    const u32 lim = (u32)kth_root((u64)(mx - a * a), 2);
    for (u32 b = a; b <= lim; ++b)
      if (two[a * a + b * b] == UNSET) two[a * a + b * b] = a | (b << 16);
  }
  std::vector<std::array<unsigned, 4>> out;
  out.reserve(ns.size());
  for (u32 n : ns) {
    std::array<unsigned, 4> ans{0, 0, 0, 0};
    bool done = false;
    for (u32 a = 0; (u64)a * a <= n && !done; ++a) {
      const u32 ma = n - a * a;
      for (u32 b = a; (u64)b * b <= ma; ++b) {
        const u32 p = two[ma - b * b];
        if (p != UNSET) {
          ans = {a, b, p & 0xffffu, p >> 16};
          done = true;
          break;
        }
      }
    }
    out.push_back(ans);
  }
  return out;
}
