#pragma once
// 8 分の wavelet matrix の k 番目 (今の首位の wm8kp と同じ) に、段の数が減らない sigma のときだけ 4 分の形へ落ちる道を足したもの。
// 段の数は 8 分が ceil(lg / 3)、4 分が ceil(lg / 2) (lg は sigma <= 2^lg を満たす最小の lg) なので、sigma が 1 以上 4 以下か
// 9 以上 16 以下のときは同じ段の数になる。そのときは 1 段あたりのブロックが 32 byte で読み出しの数も少ない 4 分で下りる。
#include <optional>
#include "pj.hpp"
#include "_shared/wavelet/wm4.hpp"
#include "_shared/wavelet/wm8.hpp"
struct Solver {
 wavelet::Compressed c;
 std::optional<wavelet::WM4<>> w4;
 std::optional<wavelet::WM8> w8;
 explicit Solver(const vector<int>& a): c(wavelet::compress(a)) {
  const int sigma= int(c.vals.size());
  int lg= 1;
  while((1 << lg) < sigma) ++lg;
  if((lg + 1) / 2 == (lg + 2) / 3) w4.emplace(c.id, u32(sigma));
  else w8.emplace(c.id, u32(sigma));
 }
 int kth_smallest(int l, int r, int k) const { return c.vals[w4 ? w4->kth(l, r, k) : w8->kthp(l, r, k)]; }
};
