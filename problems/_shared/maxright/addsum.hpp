#pragma once
#include <cassert>
#include <cstddef>
#include <type_traits>
#include <vector>
#include "common.hpp"
// 区間加算と区間和の木 (NeoLibrary の neo/base/ds/range/segtree/AddSum.hpp の写し)。
// 違いは max_right だけで、二分探索の O(log^2 n) を、2 本の木の累積を道に沿って足しながら
// 各境目で S(x) = S0[x] + x B1(x) - B2(x) を出す O(log n) の下り方に替えた。
// それ以外 (確保、段の並べ方、区間の和、区間の加算、min_left) は元のまま。
namespace maxright {
using u64= unsigned long long;
namespace addsum_detail {
constexpr int LB= 3, B= 1 << LB;
// mask[B - 1 - s + j] は j > s のとき全部 1。s 番目より後ろのレーンを選ぶ窓。
struct Mask {
 alignas(64) u64 v[2 * B];
 constexpr Mask(): v{} {
  for(int j= 0; j < B; ++j) v[B + j]= ~0ull;
 }
};
inline constexpr Mask mask{};
// 位置 [0, n) への 1 点の加算と、[0, r) の和 (0 <= r <= n) を持つ 8 分木。最初はすべて 0。
class Prefix {
 int H= 0;
 std::size_t loff[24]= {};
 detail::Vec<u64> mem;
 u64* L(int h) { return mem.data() + loff[h]; }
public:
 Prefix()= default;
 explicit Prefix(int n) {
  const std::size_t N= n;
  H= 1;
  while((N >> (H * LB)) != 0) ++H;
  std::size_t total= 0;
  for(int h= 0; h < H; ++h) loff[h]= total, total+= ((N >> ((h + 1) * LB)) + 1) << LB;
  mem.assign(total, 0);
 }
 int height() const { return H; }
 const u64* level(int h) const { return mem.data() + loff[h]; }
 [[gnu::always_inline]] void add(int p, u64 x) {
  const __m256i xv= _mm256_set1_epi64x((long long)x);
  for(int h= 0; h < H; ++h) {
   const std::size_t c= std::size_t(p) >> (h * LB);
   u64* blk= L(h) + ((c >> LB) << LB);
   const u64* m= mask.v + (B - 1 - (c & (B - 1)));
   const __m256i v0= _mm256_load_si256((const __m256i*)blk), v1= _mm256_load_si256((const __m256i*)(blk + 4));
   const __m256i m0= _mm256_loadu_si256((const __m256i*)m), m1= _mm256_loadu_si256((const __m256i*)(m + 4));
   _mm256_store_si256((__m256i*)blk, _mm256_add_epi64(v0, _mm256_and_si256(m0, xv)));
   _mm256_store_si256((__m256i*)(blk + 4), _mm256_add_epi64(v1, _mm256_and_si256(m1, xv)));
  }
 }
 [[gnu::always_inline]] u64 prefix(int r) const {
  u64 s= 0;
  for(int h= 0; h < H; ++h) s+= level(h)[std::size_t(r) >> (h * LB)];
  return s;
 }
};
template <class V> class Tree {
 int n= 0;
 detail::Vec<u64> s0;  // 初めの値の接頭辞和
 Prefix b1, b2;
 template <class F> void build(const F& init) {
  s0.assign(n + 1, 0);
  for(int i= 0; i < n; ++i) s0[i + 1]= s0[i] + u64(V(init(i)));
  b1= Prefix(n), b2= Prefix(n);
 }
 u64 prefix(int p) const { return s0[p] + u64(p) * b1.prefix(p) - b2.prefix(p); }
public:
 Tree()= default;
 explicit Tree(int n): n(n) {
  build([](int) { return V(); });
 }
 Tree(int n, V x): n(n) {
  build([&](int) { return x; });
 }
 Tree(const std::vector<V>& a): n(a.size()) {
  build([&](int i) { return a[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<V, const F&, int>, int> = 0> Tree(int n, const F& init): n(n) { build(init); }
 int size() const { return n; }
 V get(int i) const { return prod(i, i + 1); }
 V operator[](int i) const { return get(i); }
 void set(int i, V x) { apply(i, i + 1, V(u64(x) - u64(get(i)))); }
 void mul(int i, V x) { apply(i, i + 1, x); }
 // [l, r) の和。2 つの接頭辞の b1 と b2 (4 本) を同じループで読む。
 [[gnu::always_inline]] V prod(int l, int r) const {
  const int H= b1.height();
  u64 x1= 0, y1= 0, x2= 0, y2= 0;
  for(int h= 0; h < H; ++h) {
   const std::size_t il= std::size_t(l) >> (h * LB), ir= std::size_t(r) >> (h * LB);
   const u64 *p= b1.level(h), *q= b2.level(h);
   x1+= p[il], y1+= p[ir], x2+= q[il], y2+= q[ir];
  }
  return V(s0[r] - s0[l] + u64(r) * y1 - u64(l) * x1 - (y2 - x2));
 }
 V all_prod() const { return V(prefix(n)); }
 [[gnu::always_inline]] void apply(int l, int r, V x) {
  if(l >= r) return;
  const u64 d= u64(x);
  b1.add(l, d), b2.add(l, d * u64(l));
  if(r < n) b1.add(r, -d), b2.add(r, -d * u64(r));
 }
 // check(prod(l, r)) が真になる最大の r。[l, x) の和を S(x) - S(l) で出し、8 分木を
 // 根から下りながら各境目の値を比べる。x <= l の境目は空区間なので飛ばす。
 template <class C> int max_right(int l, const C& check) const {
  assert(0 <= l && l <= n && check(V()));
  if(l == n) return n;
  const int H= b1.height();
  const u64 l1= b1.prefix(l), l2= b2.prefix(l);
  // S(x) - S(l) = s0[x] + x B1(x) - B2(x) + cst (2^64 の桁あふれのまま計算する)。
  const u64 cst= l2 - s0[l] - u64(l) * l1;
  u64 a1= 0, a2= 0;  // 段を下りながら、塊の始まりでの B1 と B2
  std::size_t b= 0;
  for(int h= H - 1;; --h) {
   const int sh= h * LB;
   const std::size_t start= b << (sh + LB);
   int jb= 0;
   for(int j= 1; j < B; ++j) {
    const std::size_t x= start + (std::size_t(j) << sh);
    if(x > std::size_t(n)) break;
    if(x > std::size_t(l)) {
     const u64 v= s0[x] + u64(x) * (a1 + b1.level(h)[(b << LB) + j]) - (a2 + b2.level(h)[(b << LB) + j]) + cst;
     if(!check(V(v))) break;
    }
    jb= j;
   }
   if(h == 0) return int(start + jb);
   a1+= b1.level(h)[(b << LB) + jb], a2+= b2.level(h)[(b << LB) + jb], b= (b << LB) + jb;
  }
 }
 template <class C> int min_left(int r, const C& check) const {
  assert(0 <= r && r <= n && check(V()));
  int lo= -1, hi= r;
  while(hi - lo > 1) {
   const int mid= (lo + hi) >> 1;
   (check(prod(mid, r)) ? hi : lo)= mid;
  }
  return hi;
 }
};
}  // namespace addsum_detail
template <class V> class AddSum: public addsum_detail::Tree<V> {
public:
 using addsum_detail::Tree<V>::Tree;
};
}  // namespace maxright
