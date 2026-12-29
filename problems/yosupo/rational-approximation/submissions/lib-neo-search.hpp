#pragma once
// sb_search を 2 回呼んで解く。1 回目は pred(a, b) = (a/b <= x/y) で、x/y 以下で最大の a/b を、
// 2 回目は pred(a, b) = (a/b < x/y) で、x/y 以上で最小の c/d を求める。
// 述語は a, b <= n <= 10^9 と x, y <= 10^9 で a y <= b x (どちらも 10^18 以下) の比較。
// 書き比べの候補 (problems/_shared/sbsearch/gallop_cache.hpp) を使う。NeoLibrary に sb_search を足したら include を neo に向ける。
#include "../common.hpp"
#include "_shared/sbsearch/gallop_cache.hpp"

inline void run(const std::vector<Query>& qs, u32* out) {
  for (const auto& q : qs) {
    const u64 n = q.n, x = q.x, y = q.y;
    const auto lo = sb_search_gallop_cache(n, [&](u64 a, u64 b) { return a * y <= b * x; });
    const auto hi = sb_search_gallop_cache(n, [&](u64 a, u64 b) { return a * y < b * x; });
    out[0] = (u32)lo[0], out[1] = (u32)lo[1], out[2] = (u32)hi[2], out[3] = (u32)hi[3];
    out += 4;
  }
}
