// 期待出力を作る参照実装。
// submissions/lib.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-05)。
// Library を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。

#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// https://atcoder.jp/contests/abc331/tasks/abc331_f
// 今の Library の SegmentTree に、前向きと後ろ向きの多項式ハッシュのモノイドを載せる。
// 法は 2^61 - 1 で、基数はプロセスごとに乱択する。
// NeoLibrary の monoid::PolyHash61 を使う lib-neo.cpp とは、木の中身が違う。
#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <memory>
#include <cassert>
#include <vector>
#include <algorithm>
#include <type_traits>
#define _DETECT_BOOL(name, ...) \
 template <class, class= void> struct name: std::false_type {}; \
 template <class T> struct name<T, std::void_t<__VA_ARGS__>>: std::true_type {}; \
 template <class T> static constexpr bool name##_v= name<T>::value
#define _DETECT_TYPE(name, type1, type2, ...) \
 template <class T, class= void> struct name { \
  using type= type2; \
 }; \
 template <class T> struct name<T, std::void_t<__VA_ARGS__>> { \
  using type= type1; \
 }

template <class M> class SegmentTree {
 _DETECT_BOOL(monoid, typename T::T, decltype(&T::op), decltype(&T::ti));
 _DETECT_BOOL(dual, typename T::T, typename T::E, decltype(&T::mp), decltype(&T::cp));
 _DETECT_TYPE(nullptr_or_E, typename T::E, std::nullptr_t, typename T::E);
 using T= typename M::T;
 using E= typename nullptr_or_E<M>::type;
 int n;
 std::unique_ptr<T[]> dat;
 std::unique_ptr<E[]> laz;
 std::unique_ptr<bool[]> flg;
 inline void update(int k) { dat[k]= M::op(dat[k << 1], dat[k << 1 | 1]); }
 inline bool map(int k, E x, int sz) {
  if constexpr(std::is_invocable_r_v<bool, decltype(M::mp), T&, E, int>) return M::mp(dat[k], x, sz);
  else if constexpr(std::is_invocable_r_v<bool, decltype(M::mp), T&, E>) return M::mp(dat[k], x);
  else if constexpr(std::is_invocable_r_v<void, decltype(M::mp), T&, E, int>) return M::mp(dat[k], x, sz), true;
  else return M::mp(dat[k], x), true;
 }
 inline void prop(int k, E x, int sz) {
  if(k < n) {
   if(flg[k]) M::cp(laz[k], x);
   else laz[k]= x;
   flg[k]= true;
   if constexpr(monoid_v<M>)
    if(!map(k, x, sz)) push(k, sz), update(k);
  } else {
   if constexpr(monoid_v<M>) map(k, x, 1);
   else map(k - n, x, 1);
  }
 }
 inline void push(int k, int sz) {
  if(flg[k]) prop(k << 1, laz[k], sz >> 1), prop(k << 1 | 1, laz[k], sz >> 1), flg[k]= false;
 }
 inline bool valid(int k) const {
  int d= __builtin_clz(k) - __builtin_clz(n);
  return (n >> d) != k || ((n >> d) << d) == n;
 }
public:
 SegmentTree() {}
 SegmentTree(int n): n(n), dat(std::make_unique<T[]>(n << monoid_v<M>)) {
  if constexpr(monoid_v<M>) std::fill_n(dat.get(), n << 1, M::ti());
  if constexpr(dual_v<M>) laz= std::make_unique<E[]>(n), flg= std::make_unique<bool[]>(n), std::fill_n(flg.get(), n, false);
 }
 template <class F> SegmentTree(int n, const F& init): n(n), dat(std::make_unique<T[]>(n << monoid_v<M>)) {
  auto a= dat.get() + (n & -monoid_v<M>);
  for(int i= 0; i < n; ++i) a[i]= init(i);
  if constexpr(monoid_v<M>) build();
  if constexpr(dual_v<M>) laz= std::make_unique<E[]>(n), flg= std::make_unique<bool[]>(n), std::fill_n(flg.get(), n, false);
 }
 SegmentTree(int n, T x): SegmentTree(n, [x](int) { return x; }) {}
 SegmentTree(const std::vector<T>& v): SegmentTree(v.size(), [&v](int i) { return v[i]; }) {}
 SegmentTree(const T* bg, const T* ed): SegmentTree(ed - bg, [bg](int i) { return bg[i]; }) {}
 void build() {
  static_assert(monoid_v<M>, "\"build\" is not available\n");
  for(int i= n; --i;) update(i);
 }
 inline void unsafe_set(int i, T x) {
  static_assert(monoid_v<M>, "\"unsafe_set\" is not available\n");
  dat[i + n]= x;
 }
 inline void set(int i, T x) {
  get(i);
  if constexpr(monoid_v<M>)
   for(dat[i+= n]= x; i>>= 1;) update(i);
  else dat[i]= x;
 }
 inline void mul(int i, T x) {
  static_assert(monoid_v<M>, "\"mul\" is not available\n");
  set(i, M::op(get(i), x));
 }
 inline T get(int i) {
  i+= n;
  if constexpr(dual_v<M>)
   for(int j= 31 - __builtin_clz(i); j; --j) push(i >> j, 1 << j);
  if constexpr(monoid_v<M>) return dat[i];
  else return dat[i - n];
 }
 inline T operator[](int i) { return get(i); }
 inline T prod(int l, int r) {
  static_assert(monoid_v<M>, "\"prod\" is not available\n");
  l+= n, r+= n;
  if constexpr(dual_v<M>) {
   for(int j= 31 - __builtin_clz(l); ((l >> j) << j) != l; --j) push(l >> j, 1 << j);
   for(int j= 31 - __builtin_clz(r); ((r >> j) << j) != r; --j) push(r >> j, 1 << j);
  }
  T s1= M::ti(), s2= M::ti();
  for(; l < r; l>>= 1, r>>= 1) {
   if(l & 1) s1= M::op(s1, dat[l++]);
   if(r & 1) s2= M::op(dat[--r], s2);
  }
  return M::op(s1, s2);
 }
 inline void apply(int l, int r, E x) {
  static_assert(dual_v<M>, "\"apply\" is not available\n");
  l+= n, r+= n;
  for(int j= 31 - __builtin_clz(l); ((l >> j) << j) != l; j--) push(l >> j, 1 << j);
  for(int j= 31 - __builtin_clz(r); ((r >> j) << j) != r; j--) push(r >> j, 1 << j);
  for(int a= l, b= r, sz= 1; a < b; a>>= 1, b>>= 1, sz<<= 1) {
   if(a & 1) prop(a++, x, sz);
   if(b & 1) prop(--b, x, sz);
  }
  if constexpr(monoid_v<M>) {
   for(int j= __builtin_ctz(l) + 1; l >> j; ++j) update(l >> j);
   for(int j= __builtin_ctz(r) + 1; r >> j; ++j) update(r >> j);
  }
 }
 template <class C> int max_right(int l, const C& check) {
  static_assert(monoid_v<M>, "\"max_right\" is not available\n");
  assert(check(M::ti()));
  if(check(prod(l, n))) return n;
  T s= M::ti(), t;
  int sz= 1;
  for(get(l), l+= n;; s= t, ++l) {
   while(!(l & 1) && valid(l >> 1)) l>>= 1, sz<<= 1;
   if(!check(t= M::op(s, dat[l]))) {
    while(l < n) {
     if constexpr(dual_v<M>) push(l, sz);
     l<<= 1, sz>>= 1;
     if(check(t= M::op(s, dat[l]))) s= t, ++l;
    }
    return l - n;
   }
  }
 }
 template <class C> int min_left(int r, const C& check) {
  static_assert(monoid_v<M>, "\"min_left\" is not available\n");
  assert(check(M::ti()));
  if(check(prod(0, r))) return 0;
  T s= M::ti(), t;
  int sz= 1;
  for(get(--r), r+= n;; s= t, --r) {
   while(!valid(r)) r= r << 1 | 1, sz>>= 1;
   while((r & 1) && valid(r >> 1)) r>>= 1, sz<<= 1;
   if(!check(t= M::op(dat[r], s))) {
    while(r < n) {
     if constexpr(dual_v<M>) push(r, sz);
     r= r << 1 | 1, sz>>= 1;
     if(check(t= M::op(dat[r], s))) s= t, --r;
    }
    return r + 1 - n;
   }
  }
 }
};

using namespace std;
namespace {
using u64= unsigned long long;
constexpr u64 M= (u64(1) << 61) - 1;
inline u64 mul(u64 a, u64 b) {
 const unsigned __int128 t= (unsigned __int128)a * b;
 const u64 r= (u64(t) & M) + u64(t >> 61);
 return r >= M ? r - M : r;
}
inline u64 add(u64 a, u64 b) {
 const u64 r= a + b;
 return r >= M ? r - M : r;
}
inline u64 base() {
 static const u64 b= [] {
  random_device rd;
  u64 z= (u64(rd()) << 32 | rd()) ^ u64(chrono::steady_clock::now().time_since_epoch().count());
  z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z^= z >> 31;
  return z % (M - 512) + 256;
 }();
 return b;
}
// 前向きのハッシュ h、後ろ向きのハッシュ hr、基数の長さ乗 p。
struct Hash {
 struct T {
  u64 h, hr, p;
 };
 static T ti() { return {0, 0, 1}; }
 static T op(T a, T b) { return {add(mul(a.h, b.p), b.h), add(mul(b.hr, a.p), a.hr), mul(a.p, b.p)}; }
 static T single(char c) {
  const u64 x= u64((unsigned char)c);
  return {x, x, base()};
 }
};
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 cin >> n >> q;
 string s;
 cin >> s;
 SegmentTree<Hash> seg(n, [&](int i) { return Hash::single(s[i]); });
 string out;
 out.reserve(q * 4);
 for(int i= 0; i < q; ++i) {
  int t;
  cin >> t;
  if(t == 1) {
   int x;
   char c;
   cin >> x >> c;
   seg.set(x - 1, Hash::single(c));
  } else {
   int l, r;
   cin >> l >> r;
   const int L= l - 1, R= r, half= (R - L) / 2;
   out+= seg.prod(L, L + half).h == seg.prod(R - half, R).hr ? "Yes\n" : "No\n";
  }
 }
 fwrite(out.data(), 1, out.size(), stdout);
}
