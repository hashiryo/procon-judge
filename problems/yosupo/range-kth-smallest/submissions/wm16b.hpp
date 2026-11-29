#pragma once
// 値の種類が 16 以下のときに 1 段の表へ入る道 (wm16.hpp) のうち、n <= 255 なら行を u8 にした表 (wm16b.hpp) を使う版。
// 表の式は同じで、n が小さいときに 16 個のしきい値を 1 本の 16 byte の比較で引く。
#include <optional>
#include "pj.hpp"
#include "_shared/wavelet/wm16.hpp"
#include "_shared/wavelet/wm16b.hpp"
#include "_shared/wavelet/wm8.hpp"
struct Solver {
 wavelet::Compressed c;
 std::optional<wavelet::WM16B> wb;
 std::optional<wavelet::WM16<>> w16;
 std::optional<wavelet::WM8> w8;
 explicit Solver(const vector<int>& a): c(wavelet::compress(a)) {
  const u32 sigma= u32(c.vals.size());
  if(sigma <= 16 && c.id.size() <= 255) wb.emplace(c.id, sigma);
  else if(sigma <= 16) w16.emplace(c.id, sigma);
  else w8.emplace(c.id, sigma);
 }
 int kth_smallest(int l, int r, int k) const { return c.vals[wb ? wb->kth(l, r, k) : w16 ? w16->kth(l, r, k) : w8->kthp(l, r, k)]; }
};
