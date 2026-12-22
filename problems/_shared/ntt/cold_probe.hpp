#pragma once
// 畳み込みの初回の費用を切り分ける実験の道具 (2026-12-22)。値を取ったら、使う提出と一緒に消す。
// NeoLibrary の AVX2 の核は、作業の配列 2 本とひねりの表を最初の呼び出しで作る。
// 計測の前に済ませるものを提出ごとに変えて、写し、ページの割り当て、表、核の本体の時間を差で出す。
#include <cstdint>
#include <cstdlib>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
namespace cold_probe {
constexpr unsigned MOD= 998244353;
using K= ZMod<MOD>;
using Work= neo_ntt_avx2_internal::conv_work<MOD>;
// 写しなしで核を呼ぶ。ZMod は値を 2 MOD 未満の 32 bit で持つので、u32 の列をそのまま渡し、答えだけその場で MOD 未満に直す。
inline void conv(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
 convolve_range<Ntt>(reinterpret_cast<const K*>(a), n, reinterpret_cast<const K*>(b), m, lo, hi, reinterpret_cast<K*>(c));
 for (int k= 0; k < hi - lo; ++k) c[k]= c[k] >= MOD ? c[k] - MOD : c[k];
}
inline int cyclic_len(int n, int m) {
 int l= 1;
 while (l < n + m - 1) l<<= 1;
 return l;
}
// 作業の配列を、bytes 以上なら align にそろえて取り、advice を頼む。返す領域は free で返せる。
inline void place(int l, std::size_t align, std::size_t threshold, int advice) {
 for (auto* w : {&Work::fa, &Work::fb}) {
  if (w->n >= l) continue;
  const std::size_t bytes= (std::size_t(l) * 4 + align - 1) & ~(align - 1);
  if (bytes < threshold) continue;
  void* q= nullptr;
  if (posix_memalign(&q, align, bytes)) std::abort();
#ifdef __linux__
  madvise(q, bytes, advice);
#else
  (void)advice;
#endif
  std::free(w->p);
  w->p= static_cast<u32*>(q), w->n= l;
 }
}
inline void drop_work() {
 for (auto* w : {&Work::fa, &Work::fb}) std::free(w->p), w->p= nullptr, w->n= 0;
}
// 長さ 128 から 2^21 までの畳み込みを 1 回ずつ済ませ、表と作業の配列を作っておく。
inline void warm_up() {
 std::vector<u32> a(1 << 20, 1), c(1 << 21);
 for (int k= 6; k <= 20; ++k) conv(a.data(), 1 << k, a.data(), (1 << k) - 1, 0, (2 << k) - 2, c.data());
}
}  // namespace cold_probe
