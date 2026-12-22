#pragma once
// 実験用。include するだけで、malloc のヒープを「返さない」「huge page を頼む」に変える (glibc だけ。ほかでは何もしない)。
// HUGE_HEAP が 1 なら返さないだけ、2 なら huge page も頼む。
//
// ふつうの glibc は、128 KB 以上の確保を mmap で取って free で OS に返し、ヒープの端が空いても OS に返す。
// 取り直すたびに、4 KB ごとのページの割り当てと 0 埋めがかかる。1 にすると、一度触ったページを使い回す。
// 2 にすると、ヒープの先を 1 GB ぶん番地だけ取っておき (触るまでメモリは使わない)、2 MB の境界から先に huge page を頼む。
// 割り当ての回数が減り、ばらばらの番地を読むときの TLB の外れも減る。2 MB までしか使わないプログラムでは何も変わらない。
#include <cstdlib>
#ifndef HUGE_HEAP
#define HUGE_HEAP 2
#endif
#ifdef __GLIBC__
#include <cstdint>
#include <malloc.h>
#include <sys/mman.h>
#include <unistd.h>
namespace huge_heap_internal {
inline bool init() {
  mallopt(M_MMAP_MAX, 0), mallopt(M_TRIM_THRESHOLD, -1);
  if (HUGE_HEAP < 2) return true;
  constexpr std::uintptr_t H = 1 << 21;
  // 番地の上限で断られたら、半分にして取り直す。
  for (int pad = 1 << 30; pad >= 1 << 26; pad >>= 1) {
    mallopt(M_TOP_PAD, pad);
    if (void *p = std::malloc(1 << 18)) {  // 今の空きより大きく頼んで、ヒープを伸ばさせる
      const std::uintptr_t a = (reinterpret_cast<std::uintptr_t>(p) + H - 1) & ~(H - 1), b = reinterpret_cast<std::uintptr_t>(sbrk(0)) & ~(H - 1);
      if (a < b) madvise(reinterpret_cast<void *>(a), b - a, MADV_HUGEPAGE);
      std::free(p);
      break;
    }
  }
  mallopt(M_TOP_PAD, 1 << 26);
  return true;
}
inline const bool ready = init();
}  // namespace huge_heap_internal
#endif
