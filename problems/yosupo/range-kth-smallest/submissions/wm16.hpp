#pragma once
// 8 分の wavelet matrix の k 番目 (今の首位の wm8kp と同じ) に、値の種類が 16 以下のときに段を 1 つにする表
// (problems/_shared/wavelet/wm16.hpp) へ入る道を足したもの。8 分の形は、段の数が 4 分の形より減らない sigma では
// 4 分の形より遅いので、そのときに 1 段で引ける表に替える。x64 は AVX2 で、両端の行の差の 16 個を 8 個ずつ 1 回で比べる。
#include <optional>
#include "pj.hpp"
#include "_shared/wavelet/wm16.hpp"
#include "_shared/wavelet/wm8.hpp"
struct Solver {
 wavelet::Compressed c;
 std::optional<wavelet::WM16<>> w16;
 std::optional<wavelet::WM8> w8;
 explicit Solver(const vector<int>& a): c(wavelet::compress(a)) {
  const u32 sigma= u32(c.vals.size());
  if(sigma <= 16) w16.emplace(c.id, sigma);
  else w8.emplace(c.id, sigma);
 }
 int kth_smallest(int l, int r, int k) const { return c.vals[w16 ? w16->kth(l, r, k) : w8->kthp(l, r, k)]; }
};
