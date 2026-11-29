#pragma once
// wm16.hpp と同じ道を、x64 でも AVX2 を使わずに 1 つずつ比べる形にしたもの (problems/_shared/wavelet/wm16.hpp の WM16<false>)。
// 表の大きさと作る手間は同じで、問い合わせの比べ方だけが違う。AVX2 の 8 個ずつの比較がどれだけ効くかを、同じ束で見るために置く。
#include <optional>
#include "pj.hpp"
#include "_shared/wavelet/wm16.hpp"
#include "_shared/wavelet/wm8.hpp"
struct Solver {
 wavelet::Compressed c;
 std::optional<wavelet::WM16<false>> w16;
 std::optional<wavelet::WM8> w8;
 explicit Solver(const vector<int>& a): c(wavelet::compress(a)) {
  const u32 sigma= u32(c.vals.size());
  if(sigma <= 16) w16.emplace(c.id, sigma);
  else w8.emplace(c.id, sigma);
 }
 int kth_smallest(int l, int r, int k) const { return c.vals[w16 ? w16->kth(l, r, k) : w8->kthp(l, r, k)]; }
};
