#pragma once
// include するだけで、malloc と new が取る領域を huge page に置く。main の前にヒープを 1 GB 伸ばして MADV_HUGEPAGE を頼み、
// 大きい確保もヒープから取らせ、返した領域は OS に戻さずに使い回す。触っていない分は実際のメモリを使わない。glibc でだけ働く。
// x64 のランナーと AtCoder の判定機は、頼まないと 4 KB のページに置く設定 (THP が madvise) なので、大きい配列や節の多い木で、
// 初めて触る代価と TLB の外れが減る。
#include <cstdlib>
#ifdef __GLIBC__
#include <cstdint>
#include <malloc.h>
#include <sys/mman.h>
#include <unistd.h>
namespace huge_heap_internal {
struct Init {
  Init() {
    constexpr int PAD = 1 << 30;
    mallopt(M_MMAP_THRESHOLD, PAD), mallopt(M_TRIM_THRESHOLD, -1), mallopt(M_TOP_PAD, PAD);
    std::free(std::malloc(1 << 18));  // ここでヒープが伸びる
    constexpr std::uintptr_t H = std::uintptr_t(1) << 21;
    const std::uintptr_t e = reinterpret_cast<std::uintptr_t>(sbrk(0)) & ~(H - 1), b = (e - PAD + H - 1) & ~(H - 1);
    madvise(reinterpret_cast<void *>(b), e - b, MADV_HUGEPAGE);
  }
};
inline const Init init;
}  // namespace huge_heap_internal
#endif
