#pragma once
// msd_lsd_hp の塊の中の LSD でも、4 個ずつ見て、4 個の桁がすべて同じなら数え上げの表を 1 回だけ進める版
// (lsd11_hp_run4 と同じ手)。10^7 個では塊が 4 万個 (156 KB) あり、整列済みや逆順の入力では塊の中の上の桁が
// 長く続くので、1 個ずつ進めると振り分けが依存の鎖で詰まる。6975P-C の x64-gcc で、msd_lsd_hp の
// 整列済みのケースが一様なケースの 1.4 倍かかっていた。ほかは msd_lsd_hp と同じ。以下は msd_lsd_hp の説明。
// msd_lsd の作業用の配列を、lsd_adaptive_hp と同じく 2 MB 境界で確保して huge page を頼み、触る前に
// MADV_POPULATE_WRITE でまとめて用意させる版。10^7 個では作業用の配列が 40 MB になり、4 KB のページだと
// ページフォールトが 1 万回ほど、TLB にも 1 万ページ分の entry が要る。振り分けは幅の広い塊ごとに書くので、
// TLB の外れも減るはず。以下は msd_lsd の説明。
// 上の桁で 1 回振り分けてから、塊ごとに LSD 基数ソートで並べる版 (MSD と LSD の組み合わせ)。最初の走査で全要素の bit or と
// bit and を取り、要素によって違う bit のうち上の 8 bit で作業用の配列へ振り分ける。一様な u32 を 10^6 個なら塊は 256 個で、
// 1 つ約 3900 個 (16 KB)。塊の中は残りの bit を 8 bit 以下の桁に等分して LSD で並べ、作業用の配列と a の同じ位置を行き来する。
// 塊が L1 に載るので、全体をなめる振り分けは最初の 1 回だけで済む。塊の中でも全要素が同じ値になる桁は飛ばし、32 個以下の塊は
// 挿入ソートにする。作業用の配列は 0 で埋めない。256 個以下は std::sort に任せる。
#ifdef __linux__
#include <sys/mman.h>
#endif
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
namespace sort_msd_lsd_hp_run4 {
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
inline void insertion(u32* a, size_t n) {
 for(size_t i= 1; i < n; ++i) {
  u32 x= a[i];
  size_t j= i;
  for(; j > 0 && a[j - 1] > x; --j) a[j]= a[j - 1];
  a[j]= x;
 }
}
// B[0, m) を bit [lo, lo + w) について並べ、結果を A[0, m) に置く。A と B は同じ長さの別の領域。
inline void lsd_block(u32* A, u32* B, size_t m, int lo, int w) {
 if(w <= 0 || m <= 1) return (void)std::memcpy(A, B, m * sizeof(u32));
 if(m <= 32) {
  std::memcpy(A, B, m * sizeof(u32));
  return insertion(A, m);
 }
 const int p= (w + 7) / 8;
 int sh[3]= {}, bits[3]= {};
 for(int d= 0, s= lo; d < p; ++d) {
  bits[d]= w / p + (d < w % p);
  sh[d]= s, s+= bits[d];
 }
 u32 cnt[3][256];
 for(int d= 0; d < p; ++d) std::memset(cnt[d], 0, sizeof(u32) << bits[d]);
 const u32 m0= (1u << bits[0]) - 1, m1= (1u << bits[1]) - 1, m2= (1u << bits[2]) - 1;
 size_t i= 0;
 if(p == 1) {
  const int s0= sh[0];
  for(; i + 4 <= m; i+= 4) {
   const u32 x0= B[i], x1= B[i + 1], x2= B[i + 2], x3= B[i + 3];
   const u32 k0= x0 >> s0 & m0, k1= x1 >> s0 & m0, k2= x2 >> s0 & m0, k3= x3 >> s0 & m0;
   if((k0 == k1) & (k1 == k2) & (k2 == k3)) cnt[0][k0]+= 4;
   else ++cnt[0][k0], ++cnt[0][k1], ++cnt[0][k2], ++cnt[0][k3];
  }
  for(; i < m; ++i) ++cnt[0][B[i] >> s0 & m0];
 } else if(p == 2) {
  const int s0= sh[0], s1= sh[1];
  for(; i + 4 <= m; i+= 4) {
   const u32 x0= B[i], x1= B[i + 1], x2= B[i + 2], x3= B[i + 3];
   const u32 p0= x0 >> s0 & m0, p1= x1 >> s0 & m0, p2= x2 >> s0 & m0, p3= x3 >> s0 & m0;
   const u32 q0= x0 >> s1 & m1, q1= x1 >> s1 & m1, q2= x2 >> s1 & m1, q3= x3 >> s1 & m1;
   if((p0 == p1) & (p1 == p2) & (p2 == p3)) cnt[0][p0]+= 4;
   else ++cnt[0][p0], ++cnt[0][p1], ++cnt[0][p2], ++cnt[0][p3];
   if((q0 == q1) & (q1 == q2) & (q2 == q3)) cnt[1][q0]+= 4;
   else ++cnt[1][q0], ++cnt[1][q1], ++cnt[1][q2], ++cnt[1][q3];
  }
  for(; i < m; ++i) {
   const u32 x= B[i];
   ++cnt[0][x >> s0 & m0], ++cnt[1][x >> s1 & m1];
  }
 } else {
  const int s0= sh[0], s1= sh[1], s2= sh[2];
  for(; i + 4 <= m; i+= 4) {
   const u32 x0= B[i], x1= B[i + 1], x2= B[i + 2], x3= B[i + 3];
   const u32 p0= x0 >> s0 & m0, p1= x1 >> s0 & m0, p2= x2 >> s0 & m0, p3= x3 >> s0 & m0;
   const u32 q0= x0 >> s1 & m1, q1= x1 >> s1 & m1, q2= x2 >> s1 & m1, q3= x3 >> s1 & m1;
   const u32 r0= x0 >> s2 & m2, r1= x1 >> s2 & m2, r2= x2 >> s2 & m2, r3= x3 >> s2 & m2;
   if((p0 == p1) & (p1 == p2) & (p2 == p3)) cnt[0][p0]+= 4;
   else ++cnt[0][p0], ++cnt[0][p1], ++cnt[0][p2], ++cnt[0][p3];
   if((q0 == q1) & (q1 == q2) & (q2 == q3)) cnt[1][q0]+= 4;
   else ++cnt[1][q0], ++cnt[1][q1], ++cnt[1][q2], ++cnt[1][q3];
   if((r0 == r1) & (r1 == r2) & (r2 == r3)) cnt[2][r0]+= 4;
   else ++cnt[2][r0], ++cnt[2][r1], ++cnt[2][r2], ++cnt[2][r3];
  }
  for(; i < m; ++i) {
   const u32 x= B[i];
   ++cnt[0][x >> s0 & m0], ++cnt[1][x >> s1 & m1], ++cnt[2][x >> s2 & m2];
  }
 }
 // 全要素が同じ値になる桁を除き、残りの桁のヒストグラムを先頭からの位置に直す。
 int use[3], k= 0;
 for(int d= 0; d < p; ++d) {
  const u32 sz= 1u << bits[d];
  bool trivial= false;
  for(u32 i= 0; i < sz; ++i)
   if(cnt[d][i]) {
    trivial= cnt[d][i] == m;
    break;
   }
  if(trivial) continue;
  u32 s= 0;
  for(u32 i= 0; i < sz; ++i) {
   u32 t= cnt[d][i];
   cnt[d][i]= s, s+= t;
  }
  use[k++]= d;
 }
 u32 *src= B, *dst= A;
 for(int j= 0; j < k; ++j) {
  const int d= use[j], s= sh[d];
  const u32 mk= (1u << bits[d]) - 1;
  u32* c= cnt[d];
  size_t q= 0;
  for(; q + 4 <= m; q+= 4) {
   const u32 x0= src[q], x1= src[q + 1], x2= src[q + 2], x3= src[q + 3];
   const u32 k0= x0 >> s & mk, k1= x1 >> s & mk, k2= x2 >> s & mk, k3= x3 >> s & mk;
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
  for(; q < m; ++q) {
   u32 x= src[q];
   dst[c[x >> s & mk]++]= x;
  }
  std::swap(src, dst);
 }
 if(src != A) std::memcpy(A, src, m * sizeof(u32));
}
inline void sort(std::vector<u32>& v) {
 const size_t n= v.size();
 if(n <= 256) return std::sort(v.begin(), v.end());
 u32* a= v.data();
 u32 o= 0, e= ~0u;
 for(size_t i= 0; i < n; ++i) o|= a[i], e&= a[i];
 const u32 diff= o ^ e;
 if(!diff) return;  // 全要素が同じ値
 const int lo= __builtin_ctz(diff), hi= 31 - __builtin_clz(diff);
 const int s0= std::max(lo, hi - 7);
 const u32 m0= (1u << (hi - s0 + 1)) - 1;
 size_t cnt[256]= {}, head[256];
 for(size_t i= 0; i < n; ++i) ++cnt[a[i] >> s0 & m0];
 for(size_t d= 0, s= 0; d < 256; ++d) head[d]= s, s+= cnt[d];
 auto buf= alloc_huge(n);
 u32* b= buf.get();
 {
  size_t pos[256];
  std::memcpy(pos, head, sizeof(pos));
  for(size_t i= 0; i < n; ++i) {
   u32 x= a[i];
   b[pos[x >> s0 & m0]++]= x;
  }
 }
 for(size_t d= 0; d <= m0; ++d)
  if(cnt[d]) lsd_block(a + head[d], b + head[d], cnt[d], lo, s0 - lo);
}
}  // namespace sort_msd_lsd_hp_run4
inline void run(std::vector<unsigned>& a) { sort_msd_lsd_hp_run4::sort(a); }
