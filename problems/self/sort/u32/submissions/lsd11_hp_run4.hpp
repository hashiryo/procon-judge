#pragma once
// lsd11_hp のヒストグラムと振り分けで、4 個ずつ見て、4 個の桁がすべて同じなら数え上げの表を 1 回だけ進める版。
// 整列済み、逆順、ほぼ整列済みの入力では、上の桁の同じ値が千個ほど続く。1 個ずつ進めると、その間ずっと
// 前の書き込みが終わるのを待つ (同じ番地への読み書きが依存の鎖になる) が、4 個まとめれば鎖が 4 分の 1 になる。
// 4 個の桁が違うときは、今までどおり 1 個ずつ独立に進める (一様な入力ではこちらを通る)。表は増やさないので、
// 桁の値ごとの書き出し位置の数え直しが要らない。ほかは lsd11_hp と同じ。以下は lsd11_hp の説明。
// lsd11 (11 bit + 11 bit + 10 bit の 3 回) の作業用の配列を lsd_adaptive_hp と同じく huge page にし、ヒストグラムを見て全要素が
// 同じ値になる桁を飛ばす版。lsd_adaptive_hp との違いは、最初の bit or と bit and の走査が無く、走査がヒストグラムを作る 1 回で済む
// こと。桁の切り方は固定なので、値が 30 bit に収まる入力でも 3 回 (最上位の桁が全要素で同じなら 2 回) になる。
// ヒストグラムを作る走査で a を作業用の配列へ写しておき、残る回数が奇数なら写しから、偶数なら a から振り分けて a で終える。
#ifdef __linux__
#include <sys/mman.h>
#endif
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <vector>
namespace sort_lsd11_hp_run4 {
using u32= unsigned;
struct FreeDeleter {
 void operator()(void* p) const { std::free(p); }
};
// 2 MB 境界で確保し、huge page を頼んでから、触る前にまとめて用意させる。
inline std::unique_ptr<u32, FreeDeleter> alloc_huge(size_t n) {
 constexpr size_t H= size_t(1) << 21;
 const size_t bytes= (n * sizeof(u32) + H - 1) & ~(H - 1);
 void* p= std::aligned_alloc(H, bytes);
#ifdef __linux__
 madvise(p, bytes, MADV_HUGEPAGE);
 madvise(p, bytes, 23);  // MADV_POPULATE_WRITE
#endif
 return std::unique_ptr<u32, FreeDeleter>(static_cast<u32*>(p));
}
inline void sort(std::vector<u32>& v) {
 const size_t n= v.size();
 if(n <= 256) return std::sort(v.begin(), v.end());
 static constexpr int SH[3]= {0, 11, 22};
 static constexpr u32 MK[3]= {2047, 2047, 1023};
 u32 c0[2048]= {}, c1[2048]= {}, c2[1024]= {};
 auto buf= alloc_huge(n);
 u32 *a= v.data(), *b= buf.get();
 size_t i= 0;
 for(; i + 4 <= n; i+= 4) {
  const u32 x0= a[i], x1= a[i + 1], x2= a[i + 2], x3= a[i + 3];
  b[i]= x0, b[i + 1]= x1, b[i + 2]= x2, b[i + 3]= x3;
  const u32 p0= x0 & 2047, p1= x1 & 2047, p2= x2 & 2047, p3= x3 & 2047;
  const u32 q0= x0 >> 11 & 2047, q1= x1 >> 11 & 2047, q2= x2 >> 11 & 2047, q3= x3 >> 11 & 2047;
  const u32 r0= x0 >> 22, r1= x1 >> 22, r2= x2 >> 22, r3= x3 >> 22;
  if((p0 == p1) & (p1 == p2) & (p2 == p3)) c0[p0]+= 4;
  else ++c0[p0], ++c0[p1], ++c0[p2], ++c0[p3];
  if((q0 == q1) & (q1 == q2) & (q2 == q3)) c1[q0]+= 4;
  else ++c1[q0], ++c1[q1], ++c1[q2], ++c1[q3];
  if((r0 == r1) & (r1 == r2) & (r2 == r3)) c2[r0]+= 4;
  else ++c2[r0], ++c2[r1], ++c2[r2], ++c2[r3];
 }
 for(; i < n; ++i) {
  u32 x= a[i];
  b[i]= x;
  ++c0[x & 2047], ++c1[x >> 11 & 2047], ++c2[x >> 22];
 }
 u32* cs[3]= {c0, c1, c2};
 int use[3], k= 0;
 for(int d= 0; d < 3; ++d) {
  u32* c= cs[d];
  bool trivial= false;
  for(u32 i= 0; i <= MK[d]; ++i)
   if(c[i]) {
    trivial= c[i] == n;
    break;
   }
  if(trivial) continue;
  u32 s= 0;
  for(u32 i= 0; i <= MK[d]; ++i) {
   u32 t= c[i];
   c[i]= s, s+= t;
  }
  use[k++]= d;
 }
 u32 *src= a, *dst= b;
 if(k & 1) src= b, dst= a;
 for(int j= 0; j < k; ++j) {
  const int d= use[j], sh= SH[d];
  const u32 mk= MK[d];
  u32* c= cs[d];
  size_t p= 0;
  for(; p + 4 <= n; p+= 4) {
   const u32 x0= src[p], x1= src[p + 1], x2= src[p + 2], x3= src[p + 3];
   const u32 k0= x0 >> sh & mk, k1= x1 >> sh & mk, k2= x2 >> sh & mk, k3= x3 >> sh & mk;
   if((k0 == k1) & (k1 == k2) & (k2 == k3)) {
    const u32 t= c[k0];
    c[k0]= t + 4;
    dst[t]= x0, dst[t + 1]= x1, dst[t + 2]= x2, dst[t + 3]= x3;
   } else {
    dst[c[k0]++]= x0;
    dst[c[k1]++]= x1;
    dst[c[k2]++]= x2;
    dst[c[k3]++]= x3;
   }
  }
  for(; p < n; ++p) {
   const u32 x= src[p];
   dst[c[x >> sh & mk]++]= x;
  }
  std::swap(src, dst);
 }
}
}  // namespace sort_lsd11_hp_run4
inline void run(std::vector<unsigned>& a) { sort_lsd11_hp_run4::sort(a); }
