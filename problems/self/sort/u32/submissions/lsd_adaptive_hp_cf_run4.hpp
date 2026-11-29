#pragma once
// lsd_adaptive_hp_cf のヒストグラムと振り分けで、4 個ずつ見て、4 個の桁がすべて同じなら数え上げの表を 1 回だけ進める版。
// lsd11_hp_run4 と同じ手を、要素によって桁を選ぶこちらの版にも入れる。整列済み、逆順、ほぼ整列済みの入力では、
// 上の桁の同じ値が長く続き、1 個ずつ進めるとその間ずっと前の書き込みを待つことになる。4 個まとめれば鎖が
// 4 分の 1 になる。4 個の桁が違うときは今までどおり 1 個ずつ独立に進める。表を増やさないので、桁の値ごとの
// 書き出し位置の数え直しは要らない。ほかは lsd_adaptive_hp_cf と同じ。以下は lsd_adaptive_hp_cf の説明。
// lsd_adaptive_hp の振り分けで、数え上げの表への書き込みを、書き先の配列への書き込みより先に置かせる版 (lsd8_cf と同じ手)。
// GCC は表が局所の配列で書き先と重ならないと分かると書き先への書き込みを先に置き、7763 (Zen 3) では GCC の LSD が clang より
// 1 割 5 分ほど遅かった。表のポインタを空の asm に通して、源に書いた順 (表を読む、表に書く、書き先に書く) を保たせる。
// ほかは lsd_adaptive_hp と同じ。以下は lsd_adaptive_hp の説明。
// lsd_adaptive の作業用の配列を 2 MB 境界で確保し、MADV_HUGEPAGE で huge page を頼んでから MADV_POPULATE_WRITE でまとめて用意させる版。
// 振り分けは 2048 か所に散らばって書くので、4 KB のページだと書き先が約 1000 ページにまたがり、TLB を外しやすい。huge page なら 2 ページで済む。
// THP が無効な kernel では MADV_HUGEPAGE は効かない。Linux 以外では何もしない。ほかは lsd_adaptive と同じ。
// LSD 基数ソートで、桁の切り方を入力から決める版。最初の走査で全要素の bit or と bit and を取り、要素によって
// 違う bit (or ^ and) の最下位から最上位までだけを、11 bit 以下の桁に等分して振り分ける。値が 30 bit に収まる
// 入力なら 10 bit × 3 回、下位 16 bit がすべて 0 なら 8 bit × 2 回になる。さらにヒストグラムを見て、全要素が
// 同じ値になる桁は飛ばす。振り分けの回数が奇数なら最初に a を作業用の配列へ写し、最後が a で終わるようにする。
// 回数の見込みが最初の走査で分かるので、写しはヒストグラムを作る走査でまとめて行う。作業用の配列は 0 で埋めない。
#ifdef __linux__
#include <sys/mman.h>
#endif
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
namespace sort_lsd_adaptive_hp_cf_run4 {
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
 u32* a= v.data();
 u32 o= 0, e= ~0u;
 for(size_t i= 0; i < n; ++i) o|= a[i], e&= a[i];
 const u32 diff= o ^ e;
 if(!diff) return;  // 全要素が同じ値
 const int lo= __builtin_ctz(diff), hi= 31 - __builtin_clz(diff);
 const int w= hi - lo + 1, p= (w + 10) / 11;
 int sh[3], bits[3];
 for(int d= 0, s= lo; d < p; ++d) {
  bits[d]= w / p + (d < w % p);
  sh[d]= s, s+= bits[d];
 }
 u32 cnt[3][2048];
 for(int d= 0; d < p; ++d) std::memset(cnt[d], 0, sizeof(u32) << bits[d]);
 auto buf= alloc_huge(n);
 u32* b= buf.get();
 const bool copied= p & 1;
 if(p == 1) {
  const int s0= sh[0];
  const u32 m0= (1u << bits[0]) - 1;
  size_t i= 0;
  for(; i + 4 <= n; i+= 4) {
   const u32 x0= a[i], x1= a[i + 1], x2= a[i + 2], x3= a[i + 3];
   b[i]= x0, b[i + 1]= x1, b[i + 2]= x2, b[i + 3]= x3;
   const u32 k0= x0 >> s0 & m0, k1= x1 >> s0 & m0, k2= x2 >> s0 & m0, k3= x3 >> s0 & m0;
   if((k0 == k1) & (k1 == k2) & (k2 == k3)) cnt[0][k0]+= 4;
   else ++cnt[0][k0], ++cnt[0][k1], ++cnt[0][k2], ++cnt[0][k3];
  }
  for(; i < n; ++i) {
   const u32 x= a[i];
   b[i]= x;
   ++cnt[0][x >> s0 & m0];
  }
 } else if(p == 2) {
  const int s0= sh[0], s1= sh[1];
  const u32 m0= (1u << bits[0]) - 1, m1= (1u << bits[1]) - 1;
  size_t i= 0;
  for(; i + 4 <= n; i+= 4) {
   const u32 x0= a[i], x1= a[i + 1], x2= a[i + 2], x3= a[i + 3];
   const u32 p0= x0 >> s0 & m0, p1= x1 >> s0 & m0, p2= x2 >> s0 & m0, p3= x3 >> s0 & m0;
   const u32 q0= x0 >> s1 & m1, q1= x1 >> s1 & m1, q2= x2 >> s1 & m1, q3= x3 >> s1 & m1;
   if((p0 == p1) & (p1 == p2) & (p2 == p3)) cnt[0][p0]+= 4;
   else ++cnt[0][p0], ++cnt[0][p1], ++cnt[0][p2], ++cnt[0][p3];
   if((q0 == q1) & (q1 == q2) & (q2 == q3)) cnt[1][q0]+= 4;
   else ++cnt[1][q0], ++cnt[1][q1], ++cnt[1][q2], ++cnt[1][q3];
  }
  for(; i < n; ++i) {
   const u32 x= a[i];
   ++cnt[0][x >> s0 & m0], ++cnt[1][x >> s1 & m1];
  }
 } else {
  const int s0= sh[0], s1= sh[1], s2= sh[2];
  const u32 m0= (1u << bits[0]) - 1, m1= (1u << bits[1]) - 1, m2= (1u << bits[2]) - 1;
  size_t i= 0;
  for(; i + 4 <= n; i+= 4) {
   const u32 x0= a[i], x1= a[i + 1], x2= a[i + 2], x3= a[i + 3];
   b[i]= x0, b[i + 1]= x1, b[i + 2]= x2, b[i + 3]= x3;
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
  for(; i < n; ++i) {
   const u32 x= a[i];
   b[i]= x;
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
    trivial= cnt[d][i] == n;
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
 // 奇数回なら写しから、偶数回なら a から始めると、最後が a で終わる。
 u32 *src= a, *dst= b;
 if(k & 1) {
  if(!copied) std::memcpy(b, a, n * sizeof(u32));
  src= b, dst= a;
 }
 for(int j= 0; j < k; ++j) {
  const int d= use[j], s= sh[d];
  const u32 m= (1u << bits[d]) - 1;
  u32* c= cnt[d];
  asm("" : "+r"(c));  // c が dst と重なるかもしれないと思わせ、下の 2 つの書き込みの順を保たせる
  size_t i= 0;
  for(; i + 4 <= n; i+= 4) {
   const u32 x0= src[i], x1= src[i + 1], x2= src[i + 2], x3= src[i + 3];
   const u32 k0= x0 >> s & m, k1= x1 >> s & m, k2= x2 >> s & m, k3= x3 >> s & m;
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
  for(; i < n; ++i) {
   const u32 x= src[i], t= x >> s & m, pos= c[t];
   c[t]= pos + 1;
   dst[pos]= x;
  }
  std::swap(src, dst);
 }
}
}  // namespace sort_lsd_adaptive_hp_cf_run4
inline void run(std::vector<unsigned>& a) { sort_lsd_adaptive_hp_cf_run4::sort(a); }
