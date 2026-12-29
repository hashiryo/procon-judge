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
 // B 個 (8 の倍数) の点のうち、中にあるもの。
 template <int B> [[gnu::always_inline]] unsigned test(const C (*x)[B]) const {
  unsigned r= 0;
  for(int o= 0; o < B; o+= 8) r|= test8(x, o) << o;
  return r;
 }
 template <int B> [[gnu::always_inline]] unsigned test8(const C (*x)[B], int o) const {
  if constexpr(sizeof(C) == 4) {
   __m256i in= _mm256_set1_epi32(-1), bad= _mm256_setzero_si256();
   for(int k= 0; k < K; ++k) {
    const __m256i X= _mm256_load_si256((const __m256i*)(x[k] + o));
    in= _mm256_and_si256(in, _mm256_cmpgt_epi32(_mm256_set1_epi32(b[k]), X)), bad= _mm256_or_si256(bad, _mm256_cmpgt_epi32(_mm256_set1_epi32(a[k]), X));
   }
   return _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_andnot_si256(bad, in)));
  } else {
   unsigned r= 0;
   for(int s= 0; s < 8; s+= 4) {
    __m256i in= _mm256_set1_epi64x(-1), bad= _mm256_setzero_si256();
    for(int k= 0; k < K; ++k) {
     const __m256i X= _mm256_load_si256((const __m256i*)(x[k] + o + s));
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
 // B 個の点までの距離の 2 乗。
 template <int B> [[gnu::always_inline]] void dist(const C (*x)[B], i64 (&s)[B]) const {
  for(int i= 0; i < B; ++i) s[i]= 0;
  for(int k= 0; k < K; ++k)
   for(int i= 0; i < B; ++i) {
    const i64 d= i64(x[k][i]) - c[k];
    s[i]+= u64(d) * d;
   }
 }
 template <int B> [[gnu::always_inline]] unsigned test(const C (*x)[B]) const {
  i64 s[B];
  dist(x, s);
  unsigned r= 0;
  for(int i= 0; i < B; ++i) r|= unsigned(s[i] <= r2) << i;
  return r;
 }
 // 8 つの子の外接直方体までの距離の 2 乗。子の無い所は最大の値。
 [[gnu::always_inline]] void near(const C (*lo)[8], const C (*hi)[8], i64 (&d)[8]) const {
  for(int i= 0; i < 8; ++i) d[i]= 0;
  for(int k= 0; k < K; ++k)
   for(int i= 0; i < 8; ++i) {
    const i64 a= std::min(i64(u64(c[k]) - u64(lo[k][i])), i64(u64(hi[k][i]) - u64(c[k])));
    const u64 e= a < 0 ? 0 - u64(a) : 0;
    d[i]+= e * e;
   }
  for(int i= 0; i < 8; ++i) d[i]= lo[0][i] <= hi[0][i] ? d[i] : std::numeric_limits<i64>::max();
 }
};
}  // namespace kd8_internal
template <class pos_t, int K, class M= void, int B= 8, bool MASK= false> class Kd8 {
 static_assert(std::is_integral_v<pos_t>);
 static_assert(B == 8 || B == 16 || B == 32);
 using C= std::conditional_t<sizeof(pos_t) <= 4 && std::is_signed_v<pos_t>, int, long long>;
 using T= typename kd8_internal::TypeOf<M>::T;
 using E= typename kd8_internal::TypeOf<M>::E;
 static constexpr bool MO= Monoid<M>, AC= Action<M>;
 static constexpr int LB= std::countr_zero(unsigned(B)) - 3;  // 段 l の節の子は、2^(3 l + LB) 個の点を持つ
 // MASK なら、値が小さく写しの軽い型で、選ばれていない所に ti() を畳んで、選ばれた数で分岐しないようにする。
 static constexpr bool LIGHT= MASK && std::is_trivially_copyable_v<T> && sizeof(T) <= 8;
 using i64= long long;
public:
 using Pos= std::array<pos_t, K>;
private:
 using Box= kd8_internal::Box<C, K>;
 using Ball= kd8_internal::Ball<C, K>;
 struct alignas(64) Node {
  C lo[K][8], hi[K][8];                                                                    // 子の外接直方体 (閉区間)。子が無ければ lo > hi
  [[no_unique_address]] std::conditional_t<MO, std::array<T, 8>, kd8_internal::None> sum;  // 子の積 (子に残した作用も当てた値)
  [[no_unique_address]] std::conditional_t<AC, std::array<E, 8>, char> laz;                // 子の中へまだ配っていない作用
  unsigned lz;                                                                             // 作用の残っている子
 };
 struct alignas(32) Leaf {
  C x[K][B];
 };
 int n= 0, h= 0;  // h は節の段の数
 int off[12];     // 段 l の節の先頭
 kd8_internal::Vec<Node> nd;
 kd8_internal::Vec<Leaf> lf;
 std::vector<T> val;             // 木の順の値。B の倍数まで ti() で埋める
 std::vector<int> pos;           // 点の番号から木の順の位置
 std::vector<int> id;            // その逆
 mutable std::vector<int> work;  // 1 回の問いで通る節の番号の列。段の順に並べる
 static T unit() {
  if constexpr(MO) return M::ti();
  else return T();
 }
 static int sh(int l) { return 3 * l + LB; }
 int count(int l, int c) const { return std::min(n - (c << sh(l)), 1 << sh(l)); }  // 段 l の節の子 c (通し番号) の点の数
 static constexpr unsigned FULL= B == 32 ? ~0u : (1u << (B & 31)) - 1;
 unsigned valid(int c) const { return n - B * c >= B ? FULL : (1u << (n - B * c)) - 1; }
 template <int N> [[gnu::always_inline]] static T fold(const T* a) {
  if constexpr(N == 1) return a[0];
  else return M::op(fold<N / 2>(a), fold<N / 2>(a + N / 2));
 }
 // m に入っているものの積を acc に足す。
 template <int N> [[gnu::always_inline]] static T fold(const T* a, unsigned m, T acc) {
  if constexpr(LIGHT) {
   T b[N];
   const T e= M::ti();
   for(int i= 0; i < N; ++i) b[i]= m >> i & 1 ? a[i] : e;
   return M::op(acc, fold<N>(b));
  } else {
   for(; m; m&= m - 1) acc= M::op(acc, a[std::countr_zero(m)]);
   return acc;
  }
 }
 // c から始まる 8 つの子のうち、m に入っているものの番号を q へ並べ、次の位置を返す。
 [[gnu::always_inline]] static int* emit(int* q, int c, unsigned m) {
  for(int i= 0; i < 8; ++i) *q= c + i, q+= m >> i & 1;
  return q;
 }
 [[gnu::always_inline]] void act(Node& p, int i, const E& e, int len) {
  if constexpr(MO) apply_action<M>(p.sum[i], e, len);
  if(p.lz >> i & 1) M::cp(p.laz[i], e);
  else p.laz[i]= e, p.lz|= 1u << i;
 }
 // 段 l の節 p の子 i (通し番号 c) に残った作用を、その中へ配る。
 void push(int l, Node& p, int i, int c) {
  const E e= p.laz[i];
  p.lz^= 1u << i;
  if(l == 1) {
   T* a= &val[B * std::size_t(c)];
   for(int j= 0, m= count(1, c); j < m; ++j) apply_action<M>(a[j], e, 1);
  } else {
   Node& q= nd[off[l - 1] + c];
   for(int j= 0, m= std::min(8, (n - (c << sh(l)) + (1 << sh(l - 1)) - 1) >> sh(l - 1)); j < m; ++j) act(q, j, e, ActionLen<M> ? count(l - 1, 8 * c + j) : 1);
  }
 }
 // 境目の通る節を上の段から順に並べる。中に収まる子ごとの仕事は inside(l, 節, 節の番号, 子の集合)。段 l の列は [at[l], at[l - 1])、葉の列は
 // [at[0], 返り値)。
 template <class S, class F> [[gnu::always_inline]] int* walk(const S& s, int** at, const F& inside) const {
  int *q= work.data(), *e= q + 1;
  *q= 0;
  for(int l= h; l; --l) {
   at[l]= q;
   int* z= e;
   for(; q != e; ++q) {
    const int v= *q;
    const Node& p= nd[off[l] + v];
    const auto [hit, in]= s.test(p.lo, p.hi);
    inside(l, p, v, in, hit ^ in);
    z= emit(z, 8 * v, hit ^ in);
   }
   e= z;
  }
  return at[0]= q, e;
 }
 template <class S> T prod_(const S& s) {
  int* at[12];
  T acc= M::ti();
  int* e= walk(s, at, [&](int l, const Node& p, int v, unsigned in, unsigned part) {
   acc= fold<8>(p.sum.data(), in, acc);
   if constexpr(AC)
    for(unsigned b= part & p.lz; b; b&= b - 1) push(l, const_cast<Node&>(p), std::countr_zero(b), 8 * v + std::countr_zero(b));
  });
  for(int* q= at[0]; q != e; ++q) acc= fold<B>(&val[B * std::size_t(*q)], s.test(lf[*q].x) & valid(*q), acc);
  return acc;
 }
 template <class S> void apply_(const S& s, const E& x) {
  int* at[12];
  int* e= walk(s, at, [&](int l, const Node& q, int v, unsigned in, unsigned part) {
   Node& p= const_cast<Node&>(q);
   for(unsigned b= part & p.lz; b; b&= b - 1) push(l, p, std::countr_zero(b), 8 * v + std::countr_zero(b));
   for(unsigned b= in; b; b&= b - 1) act(p, std::countr_zero(b), x, ActionLen<M> ? count(l, 8 * v + std::countr_zero(b)) : 1);
  });
  for(int* q= at[0]; q != e; ++q) {
   const int c= *q;
   T* a= &val[B * std::size_t(c)];
   for(unsigned m= s.test(lf[c].x) & valid(c); m; m&= m - 1) apply_action<M>(a[std::countr_zero(m)], x, 1);
   if constexpr(MO) nd[off[1] + (c >> 3)].sum[c & 7]= fold<B>(a);
  }
  // 通った節の積を、下の段から作り直す。
  if constexpr(MO)
   for(int l= 1; l < h; ++l)
    for(const int* q= at[l]; q != at[l - 1]; ++q) nd[off[l + 1] + (*q >> 3)].sum[*q & 7]= fold<8>(nd[off[l] + *q].sum.data());
 }
 // 範囲に入る点の、木の順の位置の区間 [l, r) を並べて f に渡す。
 template <class S, class F> void search_(const S& s, const F& f) const {
  int* at[12];
  int* e= walk(s, at, [&](int l, const Node&, int v, unsigned in, unsigned) {
   for(unsigned b= in; b; b&= b - 1) {
    const int c= 8 * v + std::countr_zero(b);
    f(c << sh(l), (c << sh(l)) + count(l, c));
   }
  });
  for(int* q= at[0]; q != e; ++q)
   for(unsigned m= s.test(lf[*q].x) & valid(*q); m; m&= m - 1) {
    const int j= B * *q + std::countr_zero(m);
    f(j, j + 1);
   }
 }
 // 段 l の節 v の中で、c に近い子から順に調べる。best は今までの最小の距離の 2 乗、at はその点の位置。
 void near_(int l, int v, const Ball& s, i64& best, int& at) const {
  const Node& p= nd[off[l] + v];
  i64 d[8];
  s.near(p.lo, p.hi, d);
  for(;;) {
   int i= 0;
   for(int j= 1; j < 8; ++j)
    if(d[j] < d[i]) i= j;
   if(d[i] >= best) return;
   d[i]= std::numeric_limits<i64>::max();
   const int c= 8 * v + i;
   if(l > 1) near_(l - 1, c, s, best, at);
   else {
    i64 e[B];
    s.dist(lf[c].x, e);
    for(int j= 0, m= count(1, c); j < m; ++j)
     if(e[j] < best) best= e[j], at= B * c + j;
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
  while(m <= cap / 2 && cap > B) cap/= 2;
  if(cap <= B) return;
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
  const int L= (n + B - 1) / B;
  lf.resize(L), pos.resize(n), id.resize(n);
  if constexpr(!std::is_void_v<M>) val.assign(B * std::size_t(L), unit());
  for(int j= 0; j < n; ++j) {
   for(int k= 0; k < K; ++k) lf[j / B].x[k][j % B]= a[j].x[k];
   pos[a[j].id]= j, id[j]= a[j].id;
   if constexpr(!std::is_void_v<M>) val[j]= (*v)[a[j].id];
  }
  int total= 0;
  h= 0;
  for(int c= L; h == 0 || c > 1;) c= (c + 7) / 8, off[++h]= total, total+= c;
  nd.resize(total), work.resize(std::size_t(total) + L + 16);
  for(int l= 1, c= L; l <= h; ++l) {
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
      for(int j= B * q; j < std::min(n, B * q + B); ++j)
       for(int k= 0; k < K; ++k) p.lo[k][i]= std::min(p.lo[k][i], a[j].x[k]), p.hi[k][i]= std::max(p.hi[k][i], a[j].x[k]);
      if constexpr(MO) p.sum[i]= fold<B>(&val[B * q]);
     } else {
      const Node& r= nd[off[l - 1] + q];
      for(int k= 0; k < K; ++k) p.lo[k][i]= *std::min_element(r.lo[k], r.lo[k] + 8), p.hi[k][i]= *std::max_element(r.hi[k], r.hi[k] + 8);
      if constexpr(MO) p.sum[i]= fold<8>(r.sum.data());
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
  const int j= pos[i];
  T x= val[j];
  if constexpr(AC)
   for(int l= 1; l <= h; ++l) {
    const int c= j >> sh(l);
    const Node& p= nd[off[l] + (c >> 3)];
    if(p.lz >> (c & 7) & 1) apply_action<M>(x, p.laz[c & 7], 1);
   }
  return x;
 }
 void set(int i, T x) {
  const int j= pos[i];
  if constexpr(AC)
   for(int l= h; l; --l) {
    const int c= j >> sh(l);
    if(Node& p= nd[off[l] + (c >> 3)]; p.lz >> (c & 7) & 1) push(l, p, c & 7, c);
   }
  val[j]= x;
  if constexpr(MO) {
   T s= fold<B>(&val[j & -B]);
   for(int l= 1;; ++l) {
    const int c= j >> sh(l);
    Node& p= nd[off[l] + (c >> 3)];
    p.sum[c & 7]= s;
    if(l == h) break;
    s= fold<8>(p.sum.data());
   }
  }
 }
 void mul(int i, const T& x) {
  if constexpr(Commutative<M> && !AC) {
   const int j= pos[i];
   val[j]= M::op(val[j], x);
   for(int l= 1; l <= h; ++l) {
    const int c= j >> sh(l);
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
  if(n && make_box(lo, hi, b)) apply_(b, e);
 }
 void apply_ball(const Pos& c, i64 r2, const E& e) {
  if(!n) return;
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  b.r2= r2, apply_(b, e);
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
 // 範囲に入る点の番号を f に渡す (順は決めない)。
 template <class F> void search(const Pos& lo, const Pos& hi, const F& f) const {
  Box b;
  if(n && make_box(lo, hi, b))
   search_(b, [&](int l, int r) {
    for(; l < r; ++l) f(id[l]);
   });
 }
 template <class F> void search_ball(const Pos& c, i64 r2, const F& f) const {
  if(!n) return;
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  b.r2= r2, search_(b, [&](int l, int r) {
   for(; l < r; ++l) f(id[l]);
  });
 }
 // いちばん近い点の番号と、そこまでの距離の 2 乗。点が無ければ {-1, -1}。
 std::pair<int, i64> nearest(const Pos& c) const {
  if(!n) return {-1, -1};
  Ball b;
  for(int k= 0; k < K; ++k) b.c[k]= c[k];
  i64 best= std::numeric_limits<i64>::max();
  int at= 0;
  return near_(h, 0, b, best, at), std::pair(id[at], best);
 }
};
