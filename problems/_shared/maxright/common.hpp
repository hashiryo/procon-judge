#pragma once
// max_right を測る試作の土台。NeoLibrary の SegmentTree.hpp と alloc.hpp から、確保の道具をそのまま写した。
// 2 MB 境界に寄せて Linux では huge page を頼む振る舞いを、元の木とそろえるため (測る条件を変えない)。
#include <cstddef>
#include <new>
#include <utility>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
#if defined(__x86_64__)
#include <immintrin.h>
#else
#include <simde/x86/avx2.h>
#endif
namespace maxright {
// 述語。check(v) = (v >= x)。max_right(l, ge{x}) は、l 以上で最初に a[i] < x になる位置。
template <class V> struct ge {
 V x;
};
namespace detail {
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。1 MB 未満は 64 byte 境界にする。
// OFF は配列の先頭をずらす byte 数。
template <class T, std::size_t OFF= 0> struct Alloc {
 using value_type= T;
 template <class U> struct rebind {
  using other= Alloc<U, OFF>;
 };
 Alloc()= default;
 template <class U> Alloc(const Alloc<U, OFF>&) {}
 T* allocate(std::size_t n) {
  const std::size_t want= n * sizeof(T) + OFF;
  if(want < (std::size_t(1) << 20)) return reinterpret_cast<T*>(static_cast<char*>(::operator new(want, std::align_val_t(64))) + OFF);
  const std::size_t H= std::size_t(1) << 21, bytes= (want + H - 1) & ~(H - 1);
  char* p= static_cast<char*>(::operator new(bytes, std::align_val_t(H)));
#ifdef __linux__
  madvise(p, bytes, MADV_HUGEPAGE);
#endif
  return reinterpret_cast<T*>(p + OFF);
 }
 void deallocate(T* p, std::size_t n) {
  const std::size_t want= n * sizeof(T) + OFF;
  char* q= reinterpret_cast<char*>(p) - OFF;
  if(want < (std::size_t(1) << 20)) ::operator delete(q, std::align_val_t(64));
  else ::operator delete(q, std::align_val_t(std::size_t(1) << 21));
 }
 template <class U> bool operator==(const Alloc<U, OFF>&) const { return true; }
};
template <class T> using Vec= std::vector<T, Alloc<T>>;
}  // namespace detail
}  // namespace maxright
