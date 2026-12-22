#pragma once
// 初回の費用の切り分け: 305538 の作業の配列を計測の前に用意しておく。305538 の本体だけの時間になる。
#include "../common.hpp"
#define run run_305538
#include "yosupo_fastest.hpp"
#undef run
#include "_shared/ntt/fast_warm.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 u32* f= fast_warm::conv(a.data(), n, b.data(), m);
 return std::vector<u32>(f, f + n + m - 1);
}
