#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>
#include "common.hpp"
// 最小の木 (NeoLibrary の neo/base/ds/range/segtree/Min.hpp の Wide の Min 側の写し)。
// 足したのは、形の決まった述語 ge(x) (値 >= x) を受ける max_right の多重定義。段ごとに 16 個の
// 子の最小と x を AVX2 で比べ、movemask と ctz で最初に x 未満になる子を選んで下りる。
// ラムダを受ける max_right も元のまま残す。__AVX2__ のときだけ AVX2 で回し、ほかはスカラー。
namespace maxright {
namespace min_detail {
using i64= long long;
using i32= int;
// 塊 (16 レーン) の操作を、持つ型 W (i64 か i32) で分ける。p は塊の先頭 (32 byte 境界)。
template <class W> struct Lanes {
 static constexpr W PAD= std::numeric_limits<W>::max();
 static __m256i ld(const W* p) { return _mm256_load_si256((const __m256i*)p); }
 static __m256i vbest(__m256i a, __m256i b) {
  if constexpr(sizeof(W) == 4) return _mm256_min_epi32(a, b);
  else return _mm256_blendv_epi8(a, b, _mm256_cmpgt_epi64(a, b));
 }
 // 1 本の __m256i の中の最小。
 static W hbest1(__m256i m) {
  __m128i c= _mm256_castsi256_si128(m);
  const __m128i h= _mm256_extracti128_si256(m, 1);
  if constexpr(sizeof(W) == 4) {
   c= _mm_min_epi32(c, h);
   const __m128i s= _mm_shuffle_epi32(c, 0x4e);
   c= _mm_min_epi32(c, s);
   const __m128i t= _mm_shuffle_epi32(c, 0xb1);
   c= _mm_min_epi32(c, t);
   return _mm_cvtsi128_si32(c);
  } else {
   c= _mm_blendv_epi8(c, h, _mm_cmpgt_epi64(c, h));
   const __m128i s= _mm_unpackhi_epi64(c, c);
   c= _mm_blendv_epi8(c, s, _mm_cmpgt_epi64(c, s));
   return _mm_cvtsi128_si64(c);
  }
 }
 static W block(const W* p) {
  if constexpr(sizeof(W) == 4) return hbest1(vbest(ld(p), ld(p + 8)));
  else return hbest1(vbest(vbest(ld(p), ld(p + 4)), vbest(ld(p + 8), ld(p + 12))));
 }
 // レーン [lo, hi) の最小 (塊の外のレーンは PAD とみなす)。
 static W lanes(const W* p, int lo, int hi) {
  if constexpr(sizeof(W) == 4) {
   const __m256i pad= _mm256_set1_epi32(PAD);
   const __m256i L= _mm256_set1_epi32(lo - 1), R= _mm256_set1_epi32(hi);
   const __m256i i0= _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7), i1= _mm256_setr_epi32(8, 9, 10, 11, 12, 13, 14, 15);
   const __m256i k0= _mm256_and_si256(_mm256_cmpgt_epi32(i0, L), _mm256_cmpgt_epi32(R, i0));
   const __m256i k1= _mm256_and_si256(_mm256_cmpgt_epi32(i1, L), _mm256_cmpgt_epi32(R, i1));
   return hbest1(vbest(_mm256_blendv_epi8(pad, ld(p), k0), _mm256_blendv_epi8(pad, ld(p + 8), k1)));
  } else {
   const __m256i pad= _mm256_set1_epi64x(PAD);
   const __m256i L= _mm256_set1_epi64x(lo - 1), R= _mm256_set1_epi64x(hi);
   const __m256i i0= _mm256_setr_epi64x(0, 1, 2, 3), i1= _mm256_setr_epi64x(4, 5, 6, 7);
   const __m256i i2= _mm256_setr_epi64x(8, 9, 10, 11), i3= _mm256_setr_epi64x(12, 13, 14, 15);
   const __m256i k0= _mm256_and_si256(_mm256_cmpgt_epi64(i0, L), _mm256_cmpgt_epi64(R, i0));
   const __m256i k1= _mm256_and_si256(_mm256_cmpgt_epi64(i1, L), _mm256_cmpgt_epi64(R, i1));
   const __m256i k2= _mm256_and_si256(_mm256_cmpgt_epi64(i2, L), _mm256_cmpgt_epi64(R, i2));
   const __m256i k3= _mm256_and_si256(_mm256_cmpgt_epi64(i3, L), _mm256_cmpgt_epi64(R, i3));
   const __m256i a= vbest(_mm256_blendv_epi8(pad, ld(p), k0), _mm256_blendv_epi8(pad, ld(p + 4), k1));
   return hbest1(vbest(a, vbest(_mm256_blendv_epi8(pad, ld(p + 8), k2), _mm256_blendv_epi8(pad, ld(p + 12), k3))));
  }
 }
 // j 番目のレーンを v にする。ベクトルで読んで混ぜて書く。
 static void put(W* p, int j, W v) {
  if constexpr(sizeof(W) == 4) {
   __m256i* q= (__m256i*)(p + (j & ~7));
   const __m256i k= _mm256_cmpeq_epi32(_mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7), _mm256_set1_epi32(j & 7));
   _mm256_store_si256(q, _mm256_blendv_epi8(_mm256_load_si256(q), _mm256_set1_epi32(v), k));
  } else {
   __m256i* q= (__m256i*)(p + (j & ~3));
   const __m256i k= _mm256_cmpeq_epi64(_mm256_setr_epi64x(0, 1, 2, 3), _mm256_set1_epi64x(j & 3));
   _mm256_store_si256(q, _mm256_blendv_epi8(_mm256_load_si256(q), _mm256_set1_epi64x(v), k));
  }
 }
 // 塊 p のレーン [j0, 16) で最初に x 未満になるレーン。無ければ -1。塊の外は PAD なので当たらない。
 static int first_less(const W* p, int j0, W x) {
#if defined(__AVX2__)
  if constexpr(sizeof(W) == 4) {
   const __m256i xv= _mm256_set1_epi32(x);
   const unsigned m0= (unsigned)_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(xv, ld(p))));
   const unsigned m1= (unsigned)_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(xv, ld(p + 8))));
   unsigned m= (m0 | (m1 << 8)) & (~0u << j0);
   return m ? std::countr_zero(m) : -1;
  } else {
   const __m256i xv= _mm256_set1_epi64x(x);
   const unsigned m0= (unsigned)_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(xv, ld(p))));
   const unsigned m1= (unsigned)_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(xv, ld(p + 4))));
   const unsigned m2= (unsigned)_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(xv, ld(p + 8))));
   const unsigned m3= (unsigned)_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(xv, ld(p + 12))));
   unsigned m= (m0 | (m1 << 4) | (m2 << 8) | (m3 << 12)) & (~0u << j0);
   return m ? std::countr_zero(m) : -1;
  }
#else
  for(int j= j0; j < 16; ++j)
   if(p[j] < x) return j;
  return -1;
#endif
 }
};
template <class V> class Tree {
 static_assert(std::is_integral_v<V> && std::is_signed_v<V> && sizeof(V) <= 8, "Min の写しは 64 bit 以下の符号付き整数だけ");
 using W= std::conditional_t<sizeof(V) <= 4, i32, i64>;
 using Ln= Lanes<W>;
 static constexpr W PAD= Ln::PAD;
 static constexpr V TI= std::numeric_limits<V>::max();
 int n= 0, H= 0;
 std::size_t loff[8]= {};  // 段 h (0 は要素、h >= 1 は子の最小) は mem の loff[h] から。写しても壊れないようずれで持つ
 detail::Vec<W> mem;
 W* lv(int h) { return mem.data() + loff[h]; }
 const W* lv(int h) const { return mem.data() + loff[h]; }
 static W best(W a, W b) { return b < a ? b : a; }
 W block_best(int h, int b) const { return Ln::block(lv(h) + (std::size_t(b) << 4)); }
 W lanes_best(int h, int b, int lo, int hi) const { return Ln::lanes(lv(h) + (std::size_t(b) << 4), lo, hi); }
 // 段 h の子 c (l を含む) から下の、[l, 子の終わり) の最小。
 W left_path(int h, int l) const {
  W acc= PAD;
  for(int g= h - 1;; --g) {
   const int sh= 4 * g, b= l >> (sh + 4), j= (l >> sh) & 15;
   if(g == 0 || !(l & ((1 << sh) - 1))) return best(acc, lanes_best(g, b, j, 16));
   if(j < 15) acc= best(acc, lanes_best(g, b, j + 1, 16));
  }
 }
 // 段 h の子 (r - 1 を含む) から下の、[子の始まり, r) の最小。
 W right_path(int h, int r) const {
  const int x= r - 1;
  W acc= PAD;
  for(int g= h - 1;; --g) {
   const int sh= 4 * g, b= x >> (sh + 4), j= (x >> sh) & 15;
   if(g == 0 || !(r & ((1 << sh) - 1))) return best(acc, lanes_best(g, b, 0, j + 1));
   if(j > 0) acc= best(acc, lanes_best(g, b, 0, j));
  }
 }
 W range_best(int l, int r) const {
  const int x= r - 1;
  int h= H - 1, b= 0;
  for(;;) {
   const int sh= 4 * h, jl= (l >> sh) & 15, jr= (x >> sh) & 15;
   if(h == 0) return lanes_best(0, b, jl, jr + 1);
   const int sm= (1 << sh) - 1;
   if(jl != jr) {
    W res= PAD;
    int fl= jl, fr= jr + 1;
    if(l & sm) res= best(res, left_path(h, l)), fl= jl + 1;
    if(r & sm) res= best(res, right_path(h, r)), fr= jr;
    if(fl < fr) res= best(res, lanes_best(h, b, fl, fr));
    return res;
   }
   if(!(l & sm) && !(r & sm)) return lv(h)[(b << 4) + jl];
   b= (b << 4) + jl, --h;
  }
 }
 // 段 h の子 c の中で、check が最初に偽になる要素を、左から (L) か右から (!L) 探す。m はそれまでの最小。
 template <bool L, class C> int descend(int h, int c, W m, const C& check) const {
  for(int g= h - 1;; --g) {
   int j= L ? 0 : 15;
   for(;; j+= L ? 1 : -1) {
    const W t= best(m, lv(g)[(c << 4) + j]);
    if(!check(V(t))) break;
    m= t;
   }
   if(g == 0) return L ? (c << 4) + j : (c << 4) + j + 1;
   c= (c << 4) + j;
  }
 }
 // 子 (段 h の節 c) の全体が x 未満なので、その中で最初に x 未満になる位置へ下りる。
 int descend_less(int h, int c, W x) const {
  while(h > 0) {
   const int j= Ln::first_less(lv(h - 1) + (std::size_t(c) << 4), 0, x);
   if(j < 0) return n;             // ここへは来ない (子の最小が x 未満なので必ずある)
   if(h == 1) return (c << 4) + j;  // 子は葉 (位置そのもの)
   c= (c << 4) + j, --h;
  }
  return n;
 }
 template <class F> void build(const F& init) {
  int cnt[8], nb= std::max((n + 15) >> 4, 1);
  H= 0;
  std::size_t total= 0;
  for(;;) {
   cnt[H++]= nb, total+= std::size_t(nb) << 4;
   if(nb == 1) break;
   nb= (nb + 15) >> 4;
  }
  mem.assign(total, PAD);
  std::size_t o= 0;
  for(int h= 0; h < H; ++h) loff[h]= o, o+= std::size_t(cnt[h]) << 4;
  for(int i= 0; i < n; ++i) lv(0)[i]= W(init(i));
  for(int h= 1; h < H; ++h)
   for(int c= 0; c < cnt[h - 1]; ++c) lv(h)[c]= block_best(h - 1, c);
 }
public:
 Tree()= default;
 explicit Tree(int n): n(n) {
  build([](int) { return TI; });
 }
 Tree(int n, V x): n(n) {
  build([&](int) { return x; });
 }
 Tree(const std::vector<V>& a): n(a.size()) {
  build([&](int i) { return a[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<V, const F&, int>, int> = 0> Tree(int n, const F& init): n(n) { build(init); }
 int size() const { return n; }
 V get(int i) const { return V(lv(0)[i]); }
 V operator[](int i) const { return get(i); }
 [[gnu::always_inline]] void set(int i, V x) {
  Ln::put(lv(0) + ((i >> 4) << 4), i & 15, W(x));
  for(int h= 1, c= i >> 4; h < H; ++h, c>>= 4) {
   const W m= block_best(h - 1, c);
   if(lv(h)[c] == m) break;  // ここから上は変わらない
   Ln::put(lv(h) + ((c >> 4) << 4), c & 15, m);
  }
 }
 [[gnu::always_inline]] void mul(int i, V x) {
  const W v= W(x);
  for(int h= 0, c= i; h < H; ++h, c>>= 4) {
   if(!(v < lv(h)[c])) break;
   Ln::put(lv(h) + ((c >> 4) << 4), c & 15, v);
  }
 }
 [[gnu::always_inline]] V prod(int l, int r) const { return l < r ? V(range_best(l, r)) : TI; }
 V all_prod() const { return n ? V(block_best(H - 1, 0)) : TI; }
 // check(prod(l, r)) が真になる最大の r。ラムダを受ける元の形。
 template <class C> int max_right(int l, const C& check) const {
  assert(0 <= l && l <= n && check(TI));
  if(l == n) return n;
  W m= PAD;
  for(int h= 0; h < H; ++h) {
   const int sh= 4 * h, b= l >> (sh + 4);
   for(int j= ((l >> sh) & 15) + (h > 0); j < 16; ++j) {
    const int c= (b << 4) + j;
    if((i64(c) << sh) >= n) return n;
    const W t= best(m, lv(h)[c]);
    if(!check(V(t))) return h == 0 ? c : descend<true>(h, c, m, check);
    m= t;
   }
  }
  return n;
 }
 // 形の決まった述語 ge(x) を受ける max_right。check(m) が真 (m >= x) の間は、m を貯めずに
 // 子の値をそのまま x と比べられるので、段ごとに 16 個まとめて比べて下りる。
 int max_right(int l, ge<V> g) const {
  assert(0 <= l && l <= n);
  if(l == n) return n;
  const W x= W(g.x);
  // 段 0 の、l を含む塊の残り。
  if(const int j= Ln::first_less(lv(0) + ((l >> 4) << 4), l & 15, x); j >= 0) return ((l >> 4) << 4) + j;
  for(int h= 1; h < H; ++h) {
   const int sh= 4 * h, b= l >> (sh + 4);
   const int j0= ((l >> sh) & 15) + 1;
   if(const int j= Ln::first_less(lv(h) + (std::size_t(b) << 4), j0, x); j >= 0) {
    const int c= (b << 4) + j;
    return (i64(c) << sh) >= n ? n : descend_less(h, c, x);
   }
  }
  return n;
 }
 // check(prod(l, r)) が真になる最小の l。
 template <class C> int min_left(int r, const C& check) const {
  assert(0 <= r && r <= n && check(TI));
  if(r == 0) return 0;
  const int x= r - 1;
  W m= PAD;
  for(int h= 0; h < H; ++h) {
   const int sh= 4 * h, b= x >> (sh + 4);
   for(int j= ((x >> sh) & 15) - (h > 0); j >= 0; --j) {
    const int c= (b << 4) + j;
    const W t= best(m, lv(h)[c]);
    if(!check(V(t))) return h == 0 ? c + 1 : descend<false>(h, c, m, check);
    m= t;
   }
  }
  return 0;
 }
};
}  // namespace min_detail
template <class V> class Min: public min_detail::Tree<V> {
public:
 using min_detail::Tree<V>::Tree;
};
}  // namespace maxright
