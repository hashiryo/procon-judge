#pragma once
// K 次元の点の集合の 8 分の KD 木 (試作)。節は 8 つの子の外接直方体と積と遅延を並べて持ち、8 つをまとめて比べる。
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/concepts.hpp"
#include "neo/base/core/util/alloc.hpp"
#include "neo/base/core/util/simd.hpp"
namespace kd8_internal {
struct None {};
template <class T> using Vec= std::vector<T, alloc_internal::Alloc<T>>;
using u64= unsigned long long;
using i64= long long;
template <class M, bool= std::is_void_v<M>> struct TypeOf {
 using T= typename ValueOf<M>::type;
 using E= typename ActionOf<M>::type;
};
template <class M> struct TypeOf<M, true> {
 using T= None;
 using E= None;
};
// 直方体 [a, b)。
template <class C, int K> struct Box {
 C a[K], b[K];
 // 8 つの子 (外接直方体は閉区間 [lo, hi]) のうち、交わるものと、中に収まるもの。
 [[gnu::always_inline]] std::pair<unsigned, unsigned> test(const C (*lo)[8], const C (*hi)[8]) const {
  if constexpr(sizeof(C) == 4) {
   __m256i h= _mm256_set1_epi32(-1), n= _mm256_setzero_si256(), in= h, bad= n;
   for(int k= 0; k < K; ++k) {
    const __m256i L= _mm256_load_si256((const __m256i*)lo[k]), H= _mm256_load_si256((const __m256i*)hi[k]), A= _mm256_set1_epi32(a[k]), B= _mm256_set1_epi32(b[k]);
    h= _mm256_and_si256(h, _mm256_cmpgt_epi32(B, L)), n= _mm256_or_si256(n, _mm256_cmpgt_epi32(A, H)), in= _mm256_and_si256(in, _mm256_cmpgt_epi32(B, H)), bad= _mm256_or_si256(bad, _mm256_cmpgt_epi32(A, L));
   }
   const unsigned hit= _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_andnot_si256(n, h)));
   return {hit, hit & unsigned(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_andnot_si256(bad, in))))};
  } else {
   unsigned hit= 0, ins= 0;
   for(int s= 0; s < 8; s+= 4) {
    __m256i h= _mm256_set1_epi64x(-1), n= _mm256_setzero_si256(), in= h, bad= n;
    for(int k= 0; k < K; ++k) {
     const __m256i L= _mm256_load_si256((const __m256i*)(lo[k] + s)), H= _mm256_load_si256((const __m256i*)(hi[k] + s)), A= _mm256_set1_epi64x(a[k]), B= _mm256_set1_epi64x(b[k]);
     h= _mm256_and_si256(h, _mm256_cmpgt_epi64(B, L)), n= _mm256_or_si256(n, _mm256_cmpgt_epi64(A, H)), in= _mm256_and_si256(in, _mm256_cmpgt_epi64(B, H)), bad= _mm256_or_si256(bad, _mm256_cmpgt_epi64(A, L));
    }
    hit|= unsigned(_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_andnot_si256(n, h)))) << s, ins|= unsigned(_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_andnot_si256(bad, in)))) << s;
   }
   return {hit, hit & ins};
  }
 }
 // 8 つの点のうち、中にあるもの。
 [[gnu::always_inline]] unsigned test(const C (*x)[8]) const {
  if constexpr(sizeof(C) == 4) {
   __m256i in= _mm256_set1_epi32(-1), bad= _mm256_setzero_si256();
   for(int k= 0; k < K; ++k) {
    const __m256i X= _mm256_load_si256((const __m256i*)x[k]);
    in= _mm256_and_si256(in, _mm256_cmpgt_epi32(_mm256_set1_epi32(b[k]), X)), bad= _mm256_or_si256(bad, _mm256_cmpgt_epi32(_mm256_set1_epi32(a[k]), X));
   }
   return _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_andnot_si256(bad, in)));
  } else {
   unsigned r= 0;
   for(int s= 0; s < 8; s+= 4) {
    __m256i in= _mm256_set1_epi64x(-1), bad= _mm256_setzero_si256();
    for(int k= 0; k < K; ++k) {
     const __m256i X= _mm256_load_si256((const __m256i*)(x[k] + s));
     in= _mm256_and_si256(in, _mm256_cmpgt_epi64(_mm256_set1_epi64x(b[k]), X)), bad= _mm256_or_si256(bad, _mm256_cmpgt_epi64(_mm256_set1_epi64x(a[k]), X));
    }
    r|= unsigned(_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_andnot_si256(bad, in)))) << s;
   }
   return r;
  }
 }
};
// 中心 c、半径の 2 乗 r2 の球 (境界を含む)。
template <class C, int K> struct Ball {
 C c[K];
 i64 r2;
 [[gnu::always_inline]] std::pair<unsigned, unsigned> test(const C (*lo)[8], const C (*hi)[8]) const {
  u64 mn[8]= {}, mx[8]= {};
  for(int k= 0; k < K; ++k)
   for(int i= 0; i < 8; ++i) {
    const i64 a= i64(u64(c[k]) - u64(lo[k][i])), b= i64(u64(hi[k][i]) - u64(c[k]));  // 子の無い所の番兵であふれてもよいように
    const u64 d= std::min(a, b) < 0 ? 0 - u64(std::min(a, b)) : 0, f= u64(std::max(a, b));
    mn[i]+= d * d, mx[i]+= f * f;
   }
  unsigned hit= 0, in= 0;
  for(int i= 0; i < 8; ++i) hit|= unsigned(i64(mn[i]) <= r2 && lo[0][i] <= hi[0][i]) << i, in|= unsigned(i64(mx[i]) <= r2) << i;
  return {hit, hit & in};
 }
 [[gnu::always_inline]] unsigned test(const C (*x)[8]) const {
  u64 s[8]= {};
  for(int k= 0; k < K; ++k)
   for(int i= 0; i < 8; ++i) {
    const i64 d= i64(x[k][i]) - c[k];
    s[i]+= u64(d) * d;
   }
  unsigned r= 0;
  for(int i= 0; i < 8; ++i) r|= unsigned(i64(s[i]) <= r2) << i;
  return r;
 }
};
}  // namespace kd8_internal
template <class pos_t, int K, class M= void> class Kd8 {
 static_assert(std::is_integral_v<pos_t>);
 using C= std::conditional_t<sizeof(pos_t) <= 4 && std::is_signed_v<pos_t>, int, long long>;
 using T= typename kd8_internal::TypeOf<M>::T;
 using E= typename kd8_internal::TypeOf<M>::E;
 static constexpr bool MO= Monoid<M>, AC= Action<M>;
 using i64= long long;
public:
 using Pos= std::array<pos_t, K>;
private:
 using Box= kd8_internal::Box<C, K>;
 using Ball= kd8_internal::Ball<C, K>;
 struct alignas(64) Node {
  C lo[K][8], hi[K][8];                                                  // 子の外接直方体 (閉区間)。子が無ければ lo > hi
  [[no_unique_address]] std::conditional_t<MO, std::array<T, 8>, kd8_internal::None> sum;  // 子の積 (子に残した作用も当てた値)
  [[no_unique_address]] std::conditional_t<AC, std::array<E, 8>, char> laz;                // 子の中へまだ配っていない作用
  unsigned lz;                                                           // 作用の残っている子
 };
 struct alignas(32) Leaf {
  C x[K][8];
 };
 int n= 0, h= 0;  // h は節の段の数。段 l (1 始まり) の子は 8^l 個の点を持つ
 int off[12];     // 段 l の節の先頭
 kd8_internal::Vec<Node> nd;
 kd8_internal::Vec<Leaf> lf;
 std::vector<T> val;    // 木の順の値。8 の倍数まで ti() で埋める
 std::vector<int> pos;  // 点の番号から木の順の位置
 std::vector<int> id;   // その逆
 static T unit() {
  if constexpr(MO) return M::ti();
  else return T();
 }
 int count(int l, int c) const { return std::min(n - (c << 3 * l), 1 << 3 * l); }  // 段 l の節の子 c (通し番号) の点の数
 [[gnu::always_inline]] static T fold(const T* a) {
  T s= M::op(a[0], a[1]);
  for(int i= 2; i < 8; ++i) s= M::op(s, a[i]);
  return s;
 }
 [[gnu::always_inline]] void act(Node& p, int i, const E& e, int len) {
  if constexpr(MO) apply_action<M>(p.sum[i], e, len);
  if(p.lz >> i & 1) M::cp(p.laz[i], e);
  else p.laz[i]= e, p.lz|= 1u << i;
 }
 // 段 l の節 p (番号 v) の子 i に残った作用を、その中の 8 個へ配る。
 [[gnu::always_inline]] void push(int l, Node& p, int v, int i) {
  if constexpr(AC)
   if(p.lz >> i & 1) {
    const E e= p.laz[i];
    p.lz^= 1u << i;
    const int c= 8 * v + i;
    if(l == 1) {
     const int m= count(1, c);
     for(int j= 0; j < m; ++j) apply_action<M>(val[8 * c + j], e, 1);
    } else {
     Node& q= nd[off[l - 1] + c];
     const int m= std::min(8, (n - (c << 3 * l) + (1 << 3 * (l - 1)) - 1) >> 3 * (l - 1));
     for(int j= 0; j < m; ++j) act(q, j, e, count(l - 1, 8 * c + j));
    }
   }
 }
 template <class S> T prod_(const S& s) {
  T acc= M::ti();
  int st[128], sp= 0;
  st[sp++]= h << 27;
  while(sp) {
   const int l= st[--sp] >> 27, v= st[sp] & ((1 << 27) - 1);
   Node& p= nd[off[l] + v];
   const auto [hit, in]= s.test(p.lo, p.hi);
   for(unsigned b= in; b; b&= b - 1) acc= M::op(acc, p.sum[std::countr_zero(b)]);
   for(unsigned b= hit ^ in; b; b&= b - 1) {
    const int i= std::countr_zero(b), c= 8 * v + i;
    push(l, p, v, i);
    if(l > 1) st[sp++]= (l - 1) << 27 | c;
    else
     for(unsigned m= s.test(lf[c].x) & valid(c); m; m&= m - 1) acc= M::op(acc, val[8 * c + std::countr_zero(m)]);
   }
  }
  return acc;
 }
 unsigned valid(int c) const { return n - 8 * c >= 8 ? 255u : (1u << (n - 8 * c)) - 1; }
 template <class S> void apply_(int l, int v, const S& s, const E& e) {
  Node& p= nd[off[l] + v];
  const auto [hit, in]= s.test(p.lo, p.hi);
  for(unsigned b= in; b; b&= b - 1) {
   const int i= std::countr_zero(b);
   act(p, i, e, count(l, 8 * v + i));
  }
  for(unsigned b= hit ^ in; b; b&= b - 1) {
   const int i= std::countr_zero(b), c= 8 * v + i;
   push(l, p, v, i);
   if(l > 1) {
    apply_(l - 1, c, s, e);
    if constexpr(MO) p.sum[i]= fold(nd[off[l - 1] + c].sum.data());
   } else {
    for(unsigned m= s.test(lf[c].x) & valid(c); m; m&= m - 1) apply_action<M>(val[8 * c + std::countr_zero(m)], e, 1);
    if constexpr(MO) p.sum[i]= fold(&val[8 * c]);
   }
  }
 }
 template <class S, class F> void search_(const S& s, const F& f) const {
  int st[128], sp= 0;
  st[sp++]= h << 27;
  while(sp) {
   const int l= st[--sp] >> 27, v= st[sp] & ((1 << 27) - 1);
   const Node& p= nd[off[l] + v];
   const auto [hit, in]= s.test(p.lo, p.hi);
   for(unsigned b= in; b; b&= b - 1) {
    const int c= 8 * v + std::countr_zero(b);
    f(c << 3 * l, (c << 3 * l) + count(l, c));
   }
   for(unsigned b= hit ^ in; b; b&= b - 1) {
    const int c= 8 * v + std::countr_zero(b);
    if(l > 1) st[sp++]= (l - 1) << 27 | c;
    else
     for(unsigned m= s.test(lf[c].x) & valid(c); m; m&= m - 1) {
      const int j= 8 * c + std::countr_zero(m);
      f(j, j + 1);
     }
   }
  }
 }
 static bool make_box(const Pos& lo, const Pos& hi, Box& b) {
  for(int k= 0; k < K; ++k) {
   if(!(lo[k] < hi[k])) return false;
   b.a[k]= lo[k], b.b[k]= hi[k];
  }
  return true;
 }
 struct Item {
  C x[K];
  int id;
 };
 static void split(Item* a, int m, int cap, int dep) {
  while(m <= cap / 2 && cap > 8) cap/= 2;
  if(cap <= 8) return;
  const int k= dep % K;
  std::nth_element(a, a + cap / 2, a + m, [k](const Item& p, const Item& q) { return p.x[k] < q.x[k]; });
  split(a, cap / 2, cap / 2, dep + 1), split(a + cap / 2, m - cap / 2, cap / 2, dep + 1);
 }
 void init(const std::vector<Pos>& pt, const std::vector<T>* v) {
  n= int(pt.size());
  if(!n) return;
  std::vector<Item> a(n);
  for(int i= 0; i < n; ++i) {
   for(int k= 0; k < K; ++k) a[i].x[k]= pt[i][k];
   a[i].id= i;
  }
  split(a.data(), n, int(std::bit_ceil(unsigned(n))), 0);
  const int B= (n + 7) / 8;
  lf.resize(B), pos.resize(n), id.resize(n);
  if constexpr(!std::is_void_v<M>) val.assign(8 * std::size_t(B), unit());
  for(int j= 0; j < n; ++j) {
   for(int k= 0; k < K; ++k) lf[j / 8].x[k][j % 8]= a[j].x[k];
   pos[a[j].id]= j, id[j]= a[j].id;
   if constexpr(!std::is_void_v<M>) val[j]= (*v)[a[j].id];
  }
  int total= 0;
  h= 0;
  for(int c= B; h == 0 || c > 1;) c= (c + 7) / 8, off[++h]= total, total+= c;
  nd.resize(total);
  for(int l= 1, c= B; l <= h; ++l) {
   const int m= (c + 7) / 8;
   for(int v= 0; v < m; ++v) {
    Node& p= nd[off[l] + v];
    p.lz= 0;
    if constexpr(MO) p.sum.fill(M::ti());
    for(int i= 0; i < 8; ++i) {
     for(int k= 0; k < K; ++k) p.lo[k][i]= std::numeric_limits<C>::max(), p.hi[k][i]= std::numeric_limits<C>::min();
     const int q= 8 * v + i;
     if(q >= c) continue;
     if(l == 1) {
      for(int j= 8 * q; j < std::min(n, 8 * q + 8); ++j)
       for(int k= 0; k < K; ++k) p.lo[k][i]= std::min(p.lo[k][i], a[j].x[k]), p.hi[k][i]= std::max(p.hi[k][i], a[j].x[k]);
      if constexpr(MO) p.sum[i]= fold(&val[8 * q]);
     } else {
      const Node& r= nd[off[l - 1] + q];
      for(int k= 0; k < K; ++k) p.lo[k][i]= *std::min_element(r.lo[k], r.lo[k] + 8), p.hi[k][i]= *std::max_element(r.hi[k], r.hi[k] + 8);
      if constexpr(MO) p.sum[i]= fold(r.sum.data());
     }
    }
   }
   c= m;
  }
 }
public:
 Kd8()= default;
 explicit Kd8(const std::vector<Pos>& pt) requires std::is_void_v<M> { init(pt, nullptr); }
 Kd8(const std::vector<Pos>& pt, const std::vector<T>& v) requires(!std::is_void_v<M>) { init(pt, &v); }
 int size() const { return n; }
 // 点 i の値。残っている作用は、下の段ほど先に掛かったもの。
 T get(int i) const {
  int j= pos[i];
  T x= val[j];
  if constexpr(AC)
   for(int l= 1; l <= h; ++l) {
    j>>= 3;
    const Node& p= nd[off[l] + (j >> 3)];
    if(p.lz >> (j & 7) & 1) apply_action<M>(x, p.laz[j & 7], 1);
   }
  return x;
 }
 void set(int i, T x) {
  const int j= pos[i];
  if constexpr(AC)
   for(int l= h; l; --l) {
    const int c= j >> 3 * l;
    push(l, nd[off[l] + (c >> 3)], c >> 3, c & 7);
   }
  val[j]= x;
  if constexpr(MO) {
   T s= fold(&val[j & ~7]);
   for(int l= 1;; ++l) {
    const int c= j >> 3 * l;
    Node& p= nd[off[l] + (c >> 3)];
    p.sum[c & 7]= s;
    if(l == h) break;
    s= fold(p.sum.data());
   }
  }
 }
 void mul(int i, const T& x) {
  if constexpr(Commutative<M> && !AC) {
   const int j= pos[i];
   val[j]= M::op(val[j], x);
   for(int l= 1; l <= h; ++l) {
    const int c= j >> 3 * l;
    T& s= nd[off[l] + (c >> 3)].sum[c & 7];
    s= M::op(s, x);
   }
  } else set(i, M::op(get(i), x));
 }
 T prod(const Pos& lo, const Pos& hi) {
  Box b;
  return n && make_box(lo, hi, b) ? prod_(b) : M::ti();
 }
 T prod_ball(const Pos& c, i64 r2) {
  if(!n) return M::ti();
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  return b.r2= r2, prod_(b);
 }
 void apply(const Pos& lo, const Pos& hi, const E& e) {
  Box b;
  if(n && make_box(lo, hi, b)) apply_(h, 0, b, e);
 }
 void apply_ball(const Pos& c, i64 r2, const E& e) {
  if(!n) return;
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  b.r2= r2, apply_(h, 0, b, e);
 }
 int count(const Pos& lo, const Pos& hi) const {
  Box b;
  int r= 0;
  if(n && make_box(lo, hi, b)) search_(b, [&](int l, int u) { r+= u - l; });
  return r;
 }
 int count_ball(const Pos& c, i64 r2) const {
  if(!n) return 0;
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  b.r2= r2;
  int r= 0;
  return search_(b, [&](int l, int u) { r+= u - l; }), r;
 }
};
