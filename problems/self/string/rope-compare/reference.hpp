#pragma once
// 参照実装。submissions/lib-neo.hpp を、そのときの NeoLibrary の PackedSequence.hpp と PolyHash61.hpp ごと展開して固定したもの。
// 以後ライブラリを直しても期待出力が変わらない。
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木) に、monoid::PolyHash61 を載せた提出。
// コピー＆ペーストは split3 と merge で、部分列の大小は区間の積の二分探索 (lcp) で比べる。
// ---- neo/base/ds/range/segtree/PolyHash61.hpp ----
#include <cstdint>
// ---- neo/base/ds/string/RollingHash.hpp ----
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <random>
#include <string>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
// 法 2^61 - 1 の多項式のローリングハッシュ。基数 B はプロセスごとに乱択し、すべてのインスタンスで同じものを使う (別の文字列の部分文字列
// どうしも比べられる)。h[i] を s[0, i) のハッシュ、pw[i] を B^i として持ち、s[l, r) のハッシュは h[r] - h[l] B^(r - l)。2 つの部分文字列が
// 等しいかは、h[a + len] - h[b + len] = (h[a] - h[b]) B^len で見る (掛け算 1 回)。表は 2 MB 以上なら Linux では 2 MB 境界の mmap に置いて
// huge page を頼み、h は 512 個ごとに 1 つずらして置く (2 MB 境界から置いた h と pw の同じ添字の項や、2 の冪おきの項が、キャッシュの
// 同じ組に集まらないように)。procon-judge の self-string-substring-equal で書き比べた rh61_skew を写したもの。
namespace rolling_hash_internal {
using u64= std::uint64_t;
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
inline u64 sub(u64 a, u64 b) { return a >= b ? a - b : a + M - b; }
inline u64 base() {
 static const u64 B= [] {
  std::random_device rd;
  u64 z= (u64(rd()) << 32 | rd()) ^ u64(std::chrono::steady_clock::now().time_since_epoch().count());
  z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z^= z >> 31;
  return z % (M - 512) + 256;
 }();
 return B;
}
inline u64 power(u64 k) {
 u64 r= 1, b= base();
 for(; k; k>>= 1, b= mul(b, b))
  if(k & 1) r= mul(r, b);
 return r;
}
// 2 MB 以上を Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む allocator。
template <class T> struct HugeAlloc {
 using value_type= T;
 static constexpr std::size_t H= std::size_t(1) << 21, P= 4096;
 HugeAlloc()= default;
 template <class U> HugeAlloc(const HugeAlloc<U>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= H) {
   const std::size_t bytes= (n * sizeof(T) + P - 1) & ~(P - 1);
   void* m= mmap(nullptr, bytes + H, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if(m == MAP_FAILED) throw std::bad_alloc();
   char *p= static_cast<char*>(m), *a= reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(p) + H - 1) & ~(H - 1));
   if(a != p) munmap(p, a - p);
   munmap(a + bytes, p + H - a);
   madvise(a, bytes, MADV_HUGEPAGE);
   return reinterpret_cast<T*>(a);
  }
#endif
  return std::allocator<T>().allocate(n);
 }
 void deallocate(T* p, std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= H) {
   munmap(p, (n * sizeof(T) + P - 1) & ~(P - 1));
   return;
  }
#endif
  std::allocator<T>().deallocate(p, n);
 }
 template <class U> bool operator==(const HugeAlloc<U>&) const { return true; }
 template <class U> bool operator!=(const HugeAlloc<U>&) const { return false; }
};
}
class RollingHash {
 using u64= std::uint64_t;
 int n= 0;
 std::vector<u64, rolling_hash_internal::HugeAlloc<u64>> h, pw;
 static std::size_t at(int i) { return std::size_t(i) + (std::size_t(i) >> 9); }
 template <class F> void build(F&& val) {
  using namespace rolling_hash_internal;
  const u64 B= base();
  h.resize(at(n) + 1), pw.resize(n + 1);
  h[0]= 0, pw[0]= 1;
  u64 x= 0;
  for(int i= 0; i < n; ++i) x= add(mul(x, B), val(i)), h[at(i + 1)]= x, pw[i + 1]= mul(pw[i], B);
 }
public:
 RollingHash()= default;
 explicit RollingHash(const std::string& s): n(s.size()) {
  build([&](int i) { return u64((unsigned char)s[i]); });
 }
 // 値は 2^61 - 1 で割った余りで比べる。
 template <class T> explicit RollingHash(const std::vector<T>& s): n(s.size()) {
  build([&](int i) { return u64(s[i]) % rolling_hash_internal::M; });
 }
 int size() const { return n; }
 // s[l, r) のハッシュ。0 <= l <= r <= n。
 [[gnu::always_inline]] u64 get(int l, int r) const {
  using namespace rolling_hash_internal;
  return rolling_hash_internal::sub(h[at(r)], mul(h[at(l)], pw[r - l]));
 }
 // s[a, a + len) と s[b, b + len) が等しいか。a + len <= n、b + len <= n。
 [[gnu::always_inline]] bool equal(int a, int b, int len) const {
  using namespace rolling_hash_internal;
  return rolling_hash_internal::sub(h[at(a + len)], h[at(b + len)]) == mul(rolling_hash_internal::sub(h[at(a)], h[at(b)]), pw[len]);
 }
 // s[l1, r1) と s[l2, r2) が等しいか。0 <= l1 <= r1 <= n、0 <= l2 <= r2 <= n。SuffixLCP と同じ名前と意味の口。
 [[gnu::always_inline]] bool equal(int l1, int r1, int l2, int r2) const {
  using namespace rolling_hash_internal;
  const int len= r1 - l1;
  return len == r2 - l2 && rolling_hash_internal::sub(h[at(r1)], h[at(r2)]) == mul(rolling_hash_internal::sub(h[at(l1)], h[at(l2)]), pw[len]);
 }
 // 部分列の参照。元のインスタンスより長く生きられない。基数はすべてのインスタンスで同じなので、別のインスタンスの部分列どうしも
 // 比べられる。== は長さも比べる (値が 0 の項が先頭にあってもハッシュが変わらないため)。< は、最初に違う項の値を 2^61 - 1 で
 // 割った余りで比べる (char と unsigned char の列では元の値の順と同じ)。
 struct Sub {
  const RollingHash* p;
  int b, n;
  int size() const { return n; }
  std::uint64_t hash() const { return p->get(b, b + n); }
  Sub sub(int l, int r) const {
   assert(0 <= l && l <= r && r <= n);
   return {p, b + l, r - l};
  }
  Sub sub(int l) const {
   assert(0 <= l && l <= n);
   return {p, b + l, n - l};
  }
  bool operator==(const Sub& r) const { return n == r.n && hash() == r.hash(); }
  bool operator!=(const Sub& r) const { return !(*this == r); }
 };
 // s[l, r) の参照。0 <= l <= r <= n。
 Sub sub(int l, int r) const {
  assert(0 <= l && l <= r && r <= n);
  return {this, l, r - l};
 }
 // s[l, n) の参照。0 <= l <= n。
 Sub sub(int l) const {
  assert(0 <= l && l <= n);
  return {this, l, n - l};
 }
 // 2 つの参照の最長共通接頭辞の長さ。1、2、4、... と長さを倍にして範囲を絞ってから二分探索する。
 static int common_prefix(const Sub& a, const Sub& b) {
  using namespace rolling_hash_internal;
  const int lim= std::min(a.n, b.n);
  if(a.p == b.p && a.b == b.b) return lim;
  const u64 d= rolling_hash_internal::sub(a.p->h[at(a.b)], b.p->h[at(b.b)]);
  auto eq= [&](int m) { return rolling_hash_internal::sub(a.p->h[at(a.b + m)], b.p->h[at(b.b + m)]) == mul(d, a.p->pw[m]); };
  int ok= 0, ng= lim + 1;
  for(int m= 1; m <= lim; m*= 2) {
   if(!eq(m)) {
    ng= m;
    break;
   }
   ok= m;
  }
  while(ng - ok > 1) {
   const int m= (ok + ng) / 2;
   (eq(m) ? ok : ng)= m;
  }
  return ok;
 }
 // 別のインスタンスの部分列どうしの最長共通接頭辞の長さ。
 friend int lcp(const Sub& a, const Sub& b) { return common_prefix(a, b); }
 // 辞書順。最初に違う項の値を 2^61 - 1 で割った余りで比べる (char と unsigned char の列では元の値の順と同じ)。
 friend bool operator<(const Sub& a, const Sub& b) {
  const int k= common_prefix(a, b);
  return k == std::min(a.n, b.n) ? a.n < b.n : a.p->get(a.b + k, a.b + k + 1) < b.p->get(b.b + k, b.b + k + 1);
 }
 // s[a, n) と s[b, n) の最長共通接頭辞の長さ。1、2、4、... と長さを倍にして範囲を絞ってから二分探索する (LCP が L なら比べるのは
 // 2 log L 回ほど)。
 int lcp(int a, int b) const {
  using namespace rolling_hash_internal;
  const int lim= n - std::max(a, b);
  if(a == b) return lim;
  const u64 d= rolling_hash_internal::sub(h[at(a)], h[at(b)]);
  auto eq= [&](int m) { return rolling_hash_internal::sub(h[at(a + m)], h[at(b + m)]) == mul(d, pw[m]); };
  int ok= 0, ng= lim + 1;
  for(int m= 1; m <= lim; m*= 2) {
   if(!eq(m)) {
    ng= m;
    break;
   }
   ok= m;
  }
  while(ng - ok > 1) {
   const int m= (ok + ng) / 2;
   (eq(m) ? ok : ng)= m;
  }
  return ok;
 }
 // s[l1, r1) と s[l2, r2) の最長共通接頭辞の長さ。0 <= l1 <= r1 <= n、0 <= l2 <= r2 <= n。
 // lcp(i, j) と違い、r1 と r2 で打ち切る。SuffixLCP と同じ名前と意味の口。
 int lcp(int l1, int r1, int l2, int r2) const {
  using namespace rolling_hash_internal;
  const int lim= std::min(r1 - l1, r2 - l2);
  if(l1 == l2) return lim;
  const u64 d= rolling_hash_internal::sub(h[at(l1)], h[at(l2)]);
  auto eq= [&](int m) { return rolling_hash_internal::sub(h[at(l1 + m)], h[at(l2 + m)]) == mul(d, pw[m]); };
  int ok= 0, ng= lim + 1;
  for(int m= 1; m <= lim; m*= 2) {
   if(!eq(m)) {
    ng= m;
    break;
   }
   ok= m;
  }
  while(ng - ok > 1) {
   const int m= (ok + ng) / 2;
   (eq(m) ? ok : ng)= m;
  }
  return ok;
 }
 // s[l1, r1) と s[l2, r2) の辞書順の大小。前が小さければ負、等しければ 0、大きければ正。SuffixLCP と同じ名前と意味の口。
 // 最初に違う項の値を 2^61 - 1 で割った余りで比べる (char と unsigned char の列では元の値の順と同じ)。
 int compare(int l1, int r1, int l2, int r2) const {
  const int a= r1 - l1, b= r2 - l2, m= std::min(a, b), k= lcp(l1, r1, l2, r2);
  if(k == m) return (a > b) - (a < b);
  return get(l1 + k, l1 + k + 1) < get(l2 + k, l2 + k + 1) ? -1 : 1;
 }
 // 文字列 t のハッシュ (get と同じ基数)。
 static u64 hash(const std::string& t) {
  using namespace rolling_hash_internal;
  const u64 B= base();
  u64 x= 0;
  for(unsigned char c: t) x= add(mul(x, B), c);
  return x;
 }
 template <class T> static u64 hash(const std::vector<T>& t) {
  using namespace rolling_hash_internal;
  const u64 B= base();
  u64 x= 0;
  for(const T& v: t) x= add(mul(x, B), u64(v) % M);
  return x;
 }
 // ハッシュ x の文字列の後ろに、ハッシュ y で長さ len_y の文字列をつないだもののハッシュ。O(log len_y)。
 static u64 concat(u64 x, u64 y, std::size_t len_y) {
  using namespace rolling_hash_internal;
  return add(mul(x, power(len_y)), y);
 }
};

// 連結した列の多項式ハッシュのモノイド monoid::PolyHash61。
// 値は前向きのハッシュ h、後ろ向きのハッシュ hr、基数の長さ乗 p を持ち、op((h1, hr1, p1), (h2, hr2, p2)) = (h1 p2 + h2, hr2 p1 + hr1, p1 p2)、ti() = (0, 0, 1)。法は 2^61 - 1。
// 基数は RollingHash と同じプロセスごとの乱択の値を使うので、SegmentTree に載せたときの区間 [l, r) の h は、同じ列を RollingHash に渡した get(l, r) の値と一致する。
// hr は区間を逆から読んだハッシュで、回文の判定に使える (区間 [l, m) の h と区間 [m2, r) の hr を比べる)。
// 1 文字の書き換えは SegmentTree::set で、そのあとの部分列の比較は prod で O(log n)。
// SegmentTree は値が 24 byte なので二分木の汎用の形で受ける。
namespace monoid {
struct PolyHash61 {
 struct T {
  std::uint64_t h, hr, p;
 };
 static constexpr T ti() { return {0, 0, 1}; }
 [[gnu::always_inline]] static T op(T a, T b) {
  using namespace rolling_hash_internal;
  return {add(mul(a.h, b.p), b.h), add(mul(b.hr, a.p), a.hr), mul(a.p, b.p)};
 }
 // 1 項だけの値。ハッシュは v を法で割った余り、後ろ向きも同じ、基数の長さ乗は基数。
 // 文字列の文字 c は from_char(c)、std::vector<T> の値は single(v) で作る。
 [[gnu::always_inline]] static T single(std::uint64_t v) {
  using namespace rolling_hash_internal;
  const std::uint64_t x= v % M;
  return {x, x, base()};
 }
 [[gnu::always_inline]] static T from_char(char c) { return single(std::uint64_t((unsigned char)c)); }
};
}

// ---- neo/base/ds/seq/PackedSequence.hpp ----
#include <algorithm>
#include <cstddef>
#include <functional>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
// ---- neo/base/core/algebra/concepts.hpp ----
#include <type_traits>
// ライブラリが受ける構造 (値の型と static 関数を並べた struct) の判定。名前は族ごとに決める。
//   Monoid:      using T と op(T, T)、ti() (演算が 1 つの族)
//   Action:      using T、using E、mp(T&, E)、cp(E&, E) (遅延セグメント木の作用)
//   ActionLen:   mp(T&, E, int) の形 (作用が区間の長さを受ける。Euler Tour Tree と部分木の遅延用)
//   Commutative: using commute (可換であることの印)
//   Idempotent:  using idempotent (冪等であることの印。op(a, a) = a)
//   Group:       Monoid と inv(a) (群。逆元を持つモノイド)
// 受ける範囲は、今の SegmentTree などの std::void_t と decltype(&M::op) の特殊化と同じにする。関数を呼ぶ式
// (requires(typename M::T a) { M::op(a, a); }) では書かない。&M::op で、名前が 1 つの関数に決まることまで見る。
// 構造 M から値の型 T と作用の型 E を取り出す ValueOf と ActionOf もここに置く。M が T (E) を持たなければ、
// 値の型は M 自身 (int などの型を値として渡す口)、作用の型は char (作用なしの印) になる。
// 作用を当てる呼び方 (mp の 4 つの形) は apply_action にそろえる。偽を返したら節に収まらなかった (Beats)。
template <class M>
concept Monoid= requires {
 typename M::T;
 &M::op;
 &M::ti;
};
template <class M>
concept Action= requires {
 typename M::T;
 typename M::E;
 &M::mp;
 &M::cp;
};
template <class M, bool = Action<M>>
struct ActionLenV: std::false_type {};
template <class M>
struct ActionLenV<M, true>: std::integral_constant<bool, requires(typename M::T& v, const typename M::E& e, int len) { M::mp(v, e, len); }> {};
template <class M>
concept ActionLen= ActionLenV<M>::value;
// 作用 mp の 4 つの形 (bool を返す Beats の 2 つと void の 2 つ、長さつきと長さなし) をそろえて呼ぶ。偽を返したら
// 作用が節に収まらなかったので、呼ぶ側は子へ下りて作り直す (葉では必ず真を返すこと)。Len は区間の長さの型。
template <class M, class Len= int>
bool apply_action(typename M::T& v, const typename M::E& x, Len len) {
 if constexpr(std::is_invocable_r_v<bool, decltype(M::mp), typename M::T&, const typename M::E&, Len>) return M::mp(v, x, len);
 else if constexpr(std::is_invocable_r_v<bool, decltype(M::mp), typename M::T&, const typename M::E&>) return M::mp(v, x);
 else if constexpr(std::is_invocable_v<decltype(M::mp), typename M::T&, const typename M::E&, Len>) return M::mp(v, x, len), true;
 else return M::mp(v, x), true;
}
template <class M>
concept Commutative= requires { typename M::commute; };
template <class M>
concept Idempotent= requires { typename M::idempotent; };
template <class M>
concept Group= Monoid<M> && requires(typename M::T a) { M::inv(a); };
// 構造 M の値の型。M が型 T を持てばその T、持たなければ M 自身 (int などの型を値として並べる口)。
template <class M, class= void>
struct ValueOf {
 using type= M;
};
template <class M>
struct ValueOf<M, std::void_t<typename M::T>> {
 using type= typename M::T;
};
// 構造 M の作用の型。M が型 E を持てばその E、持たなければ char (作用なしの印)。
template <class M, class= void>
struct ActionOf {
 using type= char;
};
template <class M>
struct ActionOf<M, std::void_t<typename M::E>> {
 using type= typename M::E;
};

// ---- neo/base/core/util/alloc.hpp ----
#include <cstddef>
#include <new>
#include <utility>
#ifdef __linux__
#include <sys/mman.h>
#endif
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。1 MB 未満は 64 byte 境界にする。
// OFF は配列の先頭をずらす byte 数で、2 本の配列を同じ 2 MB 境界から始めないために使う。
namespace alloc_internal {
template <class T, std::size_t OFF= 0>
struct Alloc {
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
// vector の resize で新しい要素を 0 で埋めない確保 (どの要素も使う前に必ず書く配列用)。
template <class T, std::size_t OFF= 0>
struct AllocNoInit: Alloc<T, OFF> {
 using value_type= T;
 template <class U> struct rebind {
  using other= AllocNoInit<U, OFF>;
 };
 AllocNoInit()= default;
 template <class U> AllocNoInit(const AllocNoInit<U>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const AllocNoInit<U, OFF>&) const { return true; }
};
// vector の resize で新しい要素を 0 で埋めず、1 MB 以上の確保では Linux で huge page を頼んだうえで、
// 触る前に MADV_POPULATE_WRITE (23。Linux 5.14 以降で、古い kernel では EINVAL で無視される) でページを用意させる。
// 触った所だけでは 2 MB のまとまりに畳めない配列 (頂点ごとの枠のうち使わない所が残る記録など) を、
// 計測の前に用意させたいときに使う。用意させる分だけ構築の時間とメモリが増えるので、既定では使わない。
template <class T, std::size_t OFF= 0>
struct AllocPopulate: AllocNoInit<T, OFF> {
 using value_type= T;
 template <class U> struct rebind {
  using other= AllocPopulate<U, OFF>;
 };
 AllocPopulate()= default;
 template <class U> AllocPopulate(const AllocPopulate<U, OFF>&) {}
 T* allocate(std::size_t n) {
  T* p= AllocNoInit<T, OFF>::allocate(n);
#ifdef __linux__
  const std::size_t bytes= n * sizeof(T) + OFF;
  if(bytes >= (std::size_t(1) << 20)) {
   constexpr std::size_t H= std::size_t(1) << 21;
   const std::size_t len= (bytes + H - 1) & ~(H - 1);
   madvise(reinterpret_cast<char*>(p) - OFF, len, 23);
  }
#endif
  return p;
 }
 template <class U> bool operator==(const AllocPopulate<U, OFF>&) const { return true; }
};
}  // namespace alloc_internal

// 葉に要素を詰めた列の木 (永続も選べる)。要素は葉にだけ入る。内側の節は左右の子、部分木の要素数、高さ、両端の葉の長さ、モノイドの積を持つ。
// 葉は 2D 個まで入り、木が 2 つ以上の葉を持つとき、両端を除く葉は D 個以上を持つ。D はテンプレートの引数で選び、0 なら要素の大きさから決める。
// 均衡は AVL でとる (左右の部分木の高さの差を 1 以下に保つ)。永続のときはどの操作も道の上の節を写して新しい根を作るので、木の値を写せば版の写しになる。
// 葉を詰めると節の数が要素数の D 分の 1 ほどになり、永続で写す節が減る。AVL は回転以外で節を写さない (赤黒木は色の付け替えでも写す)。
// 構造体 M の決まりは WeightBalancedTree と同じで、モノイドは T、ti、op。M の代わりに int などの型を渡すと値を並べるだけの列になる。
// 葉と節を別の配列に置き、節は子の番号 (負なら葉) と要る欄だけを持つ。
// - 同じ型の木は節と葉の置き場を共有するので、別の木どうしで切り貼りできる。置き場は伸びる配列で、1 MB 以上は 2 MB 境界に置いて huge page を
//   頼む (Linux のみ)。永続では操作のたびに節と葉を新しく作るので、全体の大きさが分かれば reserve で先に取ると、配列を作り直して写す分を省ける。
// - 永続のときは、pool_empty() が置き場の伸び (前の gc で生きていた量の 2 倍、少なくとも 2^22 を 16 byte と数えた量) を知らせ、
//   gc(版の列) が渡した版から届く節と葉に印を付けて置き場の前へ詰め、版の根を書き換える。詰める前の半分より多くが生き残ったときは、
//   次までの伸びを 4 倍に広げる。永続しないときは、split で外れた節と葉を使い回すので gc は要らない (pool_empty() は偽を返す)。
// - merge は、境目の葉がどちらも D 個以上なら join でつなぐ。短いときは高い方の背を下りて境目まで行き、2 つの葉を 1 つにまとめるか
//   半分ずつに分け直す。まとめても D 個に届かないときは、両端の葉を外して隣の葉ともまとめ直す。split は葉で割って道を join で組み直す。
// - ハッシュのモノイド (monoid::PolyHash61 など) を載せると、区間の積が部分列のハッシュになる。equal、lcp、compare はその積を比べる口で、
//   2 つの区間の equal と lcp は区間の積の二分探索、lcp_descent は区間を切り出して 2 本の木を同時に降りる (永続のときだけ)。
namespace packed_sequence_internal {
// モノイドの判定は neo/base/core/algebra/concepts.hpp (Monoid)。
// 値の型は ValueOf から取る。
// ハッシュの値の型 T が同じハッシュを表すかの判定。M が static bool same(T, T) を持てばそれを使い、
// 持たなければ T の == を使う (ハッシュのモノイドの値は == を持たないことがあるため)。
template <class M, class T, class= void> struct same_hash {
 [[gnu::always_inline]] static bool call(const T& a, const T& b) { return a == b; }
};
template <class M, class T>
struct same_hash<M, T, std::void_t<decltype(M::same(std::declval<T>(), std::declval<T>()))>> {
 [[gnu::always_inline]] static bool call(const T& a, const T& b) { return M::same(a, b); }
};
}  // namespace packed_sequence_internal
template <class M, bool PERSIST= false, int D= 0> class PackedSequence {
 using T= typename ValueOf<M>::type;
 static constexpr bool MO= Monoid<M>;
 using S= std::conditional_t<MO, T, char>;
 // DD は葉の長さの下限 (両端を除く)、CAP は葉の容量。D = 0 なら葉が 64 byte ほどになるように決める。
 static constexpr int DD= D > 0 ? D : std::clamp<int>(64 / int(sizeof(T)), 1, 32);
 static constexpr int CAP= 2 * DD;
 using L8= std::conditional_t<(CAP < 256), unsigned char, unsigned short>;
 static_assert(D >= 0, "葉の大きさ D は 0 (自動) か正");
 static_assert(CAP >= 2, "葉の容量は 2 以上");
 static_assert(CAP <= 65535, "葉の長さは 16 bit に収める");
 struct Node {
  int ch[2];        // 正なら内側の節、負なら葉 (葉は -ch 番)
  unsigned sz;      // 部分木の要素数
  L8 fr, bk;        // 部分木の左端と右端の葉の長さ
  unsigned char h;  // 高さ (葉は 0、空は -1)
  S sum;            // 部分木の積
 };
 struct Leaf {
  T a[CAP];      // 要素
  L8 len;        // 入っている要素数
  S sum;         // 葉の積
 };
 template <class U> using Vec= std::vector<U, alloc_internal::Alloc<U>>;
 static inline Vec<Node> nd= Vec<Node>(1);  // 0 は空の木
 static inline Vec<Leaf> lf= Vec<Leaf>(1);
 static inline std::vector<int> free_nd, free_lf;
 // 置き場の量を 16 byte を 1 として数える。葉は要素の配列を持つので、大きさの比で数える。
 static constexpr std::size_t NODE_UNITS= (sizeof(Node) + 15) / 16, LEAF_UNITS= (sizeof(Leaf) + 15) / 16;
 static inline std::size_t gc_at= std::size_t(1) << 22;
 [[gnu::always_inline]] static unsigned isz(int i) { return i > 0 ? nd[i].sz : i < 0 ? lf[-i].len : 0; }
 [[gnu::always_inline]] static int ih(int i) { return i > 0 ? nd[i].h : (i < 0 ? 0 : -1); }
 [[gnu::always_inline]] static T isum(int i) {
  if constexpr(MO) return i > 0 ? T(nd[i].sum) : T(lf[-i].sum);
  else return T();
 }
 [[gnu::always_inline]] static unsigned ifr(int i) { return i > 0 ? nd[i].fr : (i < 0 ? lf[-i].len : 0); }
 [[gnu::always_inline]] static unsigned ibk(int i) { return i > 0 ? nd[i].bk : (i < 0 ? lf[-i].len : 0); }
 static T fold_arr(const T* p, int n) {
  T s= M::ti();
  for(int i= 0; i < n; ++i) s= M::op(s, p[i]);
  return s;
 }
 static int new_leaf() {
  if constexpr(!PERSIST)
   if(!free_lf.empty()) {
    const int i= free_lf.back();
    free_lf.pop_back();
    return i;
   }
  lf.emplace_back();
  return int(lf.size() - 1);
 }
 static int new_node() {
  if constexpr(!PERSIST)
   if(!free_nd.empty()) {
    const int i= free_nd.back();
    free_nd.pop_back();
    return i;
   }
  nd.emplace_back();
  return int(nd.size() - 1);
 }
 static int copy_node(int i) {
  const Node n= nd[i];
  const int j= new_node();
  nd[j]= n;
  return j;
 }
 [[gnu::always_inline]] static int own(int i) {
  if constexpr(PERSIST) return copy_node(i);
  else return i;
 }
 static void release(int c) {
  if constexpr(!PERSIST) {
   if(c > 0) free_nd.push_back(c);
   else if(c < 0) free_lf.push_back(-c);
  }
 }
 // 要素の列 p[0, len) から葉を作る。len は 1 以上 CAP 以下。
 static int make_leaf(const T* p, int len) {
  const int i= new_leaf();
  Leaf& x= lf[i];
  std::copy(p, p + len, x.a);
  x.len= (L8)len;
  if constexpr(MO) x.sum= fold_arr(x.a, len);
  return -i;
 }
 static int make_leaf1(const T& v) {
  const int i= new_leaf();
  Leaf& x= lf[i];
  x.a[0]= v, x.len= 1;
  if constexpr(MO) x.sum= M::op(M::ti(), v);
  return -i;
 }
 [[gnu::always_inline]] static void update(int i) {
  const int l= nd[i].ch[0], r= nd[i].ch[1];
  nd[i].sz= isz(l) + isz(r);
  nd[i].h= (unsigned char)(1 + std::max(ih(l), ih(r)));
  nd[i].fr= (L8)ifr(l), nd[i].bk= (L8)ibk(r);
  if constexpr(MO) nd[i].sum= M::op(isum(l), isum(r));
 }
 // i と右の子 r を左回転する (どちらも自分が持っている節)。r が新しい根になる。
 [[gnu::always_inline]] static int rot_left(int i, int r) {
  nd[i].ch[1]= nd[r].ch[0];
  update(i);
  nd[r].ch[0]= i;
  update(r);
  return r;
 }
 [[gnu::always_inline]] static int rot_right(int i, int l) {
  nd[i].ch[0]= nd[l].ch[1];
  update(i);
  nd[l].ch[1]= i;
  update(l);
  return l;
 }
 // 高さの差が 2 になった節 i (自分が持っている) を回転で直す。子は写してから触る。
 static int rebalance(int i) {
  const int l= nd[i].ch[0], r= nd[i].ch[1];
  const int hl= ih(l), hr= ih(r);
  if(hl > hr + 1) {
   int nl= own(l);
   if(ih(nd[l].ch[0]) < ih(nd[l].ch[1])) {  // 左の子の右が高い: 二重回転
    int nr= nd[l].ch[1];
    if constexpr(PERSIST) nr= copy_node(nr);
    nl= rot_left(nl, nr);
    nd[i].ch[0]= nl, update(i);
   }
   return rot_right(i, nl);
  }
  if(hr > hl + 1) {
   int nr= own(r);
   if(ih(nd[r].ch[1]) < ih(nd[r].ch[0])) {  // 右の子の左が高い: 二重回転
    int nl= nd[r].ch[0];
    if constexpr(PERSIST) nl= copy_node(nl);
    nr= rot_right(nr, nl);
    nd[i].ch[1]= nr, update(i);
   }
   return rot_left(i, nr);
  }
  return i;
 }
 // 2 つの木を高さがそろうまで重い方の背を下りてつなぐ。どちらも空でないこと。
 static int join(int a, int b) {
  if(!a) return b;
  if(!b) return a;
  const int ha= ih(a), hb= ih(b);
  if(ha > hb + 1) {
   int na= a;
   if constexpr(PERSIST) na= copy_node(a);
   nd[na].ch[1]= join(nd[a].ch[1], b);
   update(na);
   return rebalance(na);
  }
  if(hb > ha + 1) {
   int nb= b;
   if constexpr(PERSIST) nb= copy_node(b);
   nd[nb].ch[0]= join(a, nd[b].ch[0]);
   update(nb);
   return rebalance(nb);
  }
  const int i= new_node();
  nd[i].ch[0]= a, nd[i].ch[1]= b, update(i);
  return i;
 }
 // 木 i の末尾 (先頭) の葉を外して out に入れ、残りの木を返す。
 static int pop_last(int i, int& out) {
  if(i < 0) {
   out= i;
   return 0;
  }
  const int r= nd[i].ch[1];
  if(r < 0) {
   out= r;
   const int l= nd[i].ch[0];
   release(i);
   return l;
  }
  const int nr= pop_last(r, out);
  int ni= i;
  if constexpr(PERSIST) ni= copy_node(i);
  nd[ni].ch[1]= nr;
  update(ni);
  return rebalance(ni);
 }
 static int pop_first(int i, int& out) {
  if(i < 0) {
   out= i;
   return 0;
  }
  const int l= nd[i].ch[0];
  if(l < 0) {
   out= l;
   const int r= nd[i].ch[1];
   release(i);
   return r;
  }
  const int nl= pop_first(l, out);
  int ni= i;
  if constexpr(PERSIST) ni= copy_node(i);
  nd[ni].ch[0]= nl;
  update(ni);
  return rebalance(ni);
 }
 // 2 つの葉を 1 つにまとめるか、半分ずつに分け直す。返す木の葉はどれも D 個以上になる。
 static int glue(int x, int y) {
  const int xi= -x, yi= -y;
  const int lx= lf[xi].len, ly= lf[yi].len, tot= lx + ly;
  if(tot <= CAP) {
   const int z= new_leaf();
   Leaf& Z= lf[z];
   std::copy(lf[xi].a, lf[xi].a + lx, Z.a);
   std::copy(lf[yi].a, lf[yi].a + ly, Z.a + lx);
   Z.len= (L8)tot;
   if constexpr(MO) Z.sum= M::op(isum(x), isum(y));
   release(x), release(y);
   return -z;
  }
  const int m= tot / 2;
  const int z1= new_leaf(), z2= new_leaf();
  Leaf& A= lf[z1];
  Leaf& B= lf[z2];
  for(int k= 0; k < m; ++k) A.a[k]= k < lx ? lf[xi].a[k] : lf[yi].a[k - lx];
  for(int k= m; k < tot; ++k) B.a[k - m]= k < lx ? lf[xi].a[k] : lf[yi].a[k - lx];
  A.len= (L8)m, B.len= (L8)(tot - m);
  if constexpr(MO) A.sum= fold_arr(A.a, m), B.sum= fold_arr(B.a, tot - m);
  release(x), release(y);
  const int i= new_node();
  nd[i].ch[0]= -z1, nd[i].ch[1]= -z2, update(i);
  return i;
 }
 // 2 つの木をつなぐ。境目の葉が短いときは、境目まで下りて葉どうしをまとめる。
 static int merge(int a, int b) {
  if(!a) return b;
  if(!b) return a;
  if(ibk(a) >= DD && ifr(b) >= DD) return join(a, b);
  if(ibk(a) + ifr(b) < DD) {  // まとめても D 個に届かないときは、両端の葉を外して隣の葉ともまとめ直す (まれ)
   int x, y;
   int a2= pop_last(a, x);
   int b2= pop_first(b, y);
   int z= glue(x, y);
   if(z < 0 && lf[-z].len < DD) {
    if(a2) {
     int w;
     a2= pop_last(a2, w);
     z= glue(w, z);
    } else if(b2) {
     int w;
     b2= pop_first(b2, w);
     z= glue(z, w);
    }
   }
   return join(join(a2, z), b2);
  }
  return merge_seam(a, b);
 }
 // 高い方の背を下りて境目の葉まで行き、葉どうしをまとめて戻りに直す。境目の 2 つの葉の合計が D 以上であること。
 static int merge_seam(int a, int b) {
  if(a < 0 && b < 0) return glue(a, b);
  if(ih(a) >= ih(b)) {
   int na= a;
   if constexpr(PERSIST) na= copy_node(a);
   nd[na].ch[1]= merge_seam(nd[a].ch[1], b);
   update(na);
   return rebalance(na);
  }
  int nb= b;
  if constexpr(PERSIST) nb= copy_node(b);
  nd[nb].ch[0]= merge_seam(a, nd[b].ch[0]);
  update(nb);
  return rebalance(nb);
 }
 // i を先頭から k 個で割る (0 < k < size(i))。0 番は左、1 番は右を返す。
 static std::pair<int, int> split_(int i, unsigned k) {
  if(i < 0) {
   const int xi= -i, len= lf[xi].len;
   const int ai= new_leaf(), bi= new_leaf();
   Leaf& A= lf[ai];
   Leaf& B= lf[bi];
   for(int t= 0; t < (int)k; ++t) A.a[t]= lf[xi].a[t];
   for(int t= (int)k; t < len; ++t) B.a[t - k]= lf[xi].a[t];
   A.len= (L8)k, B.len= (L8)(len - k);
   if constexpr(MO) A.sum= fold_arr(A.a, k), B.sum= fold_arr(B.a, len - k);
   release(i);
   return {-ai, -bi};
  }
  const int l= nd[i].ch[0], r= nd[i].ch[1];
  const unsigned ls= isz(l);
  if(k < ls) {
   release(i);
   const auto [a, b]= split_(l, k);
   return {a, join(b, r)};
  }
  if(k > ls) {
   release(i);
   const auto [a, b]= split_(r, k - ls);
   return {join(l, a), b};
  }
  release(i);
  return {l, r};
 }
 [[gnu::always_inline]] static T get_(int i, unsigned k) {
  while(i > 0) {
   const int l= nd[i].ch[0];
   const unsigned ls= isz(l);
   if(k < ls) i= l;
   else {
    k-= ls;
    i= nd[i].ch[1];
   }
  }
  return lf[-i].a[k];
 }
 static int set_(int i, unsigned k, const T& v) {
  if(i < 0) {
   int xi= -i;
   if constexpr(PERSIST) {
    const int ni= new_leaf();
    lf[ni]= lf[xi];
    xi= ni;
   }
   lf[xi].a[k]= v;
   if constexpr(MO) lf[xi].sum= fold_arr(lf[xi].a, lf[xi].len);
   return -xi;
  }
  int ni= i;
  if constexpr(PERSIST) ni= copy_node(i);
  const int l= nd[ni].ch[0];
  const unsigned ls= isz(l);
  if(k < ls) nd[ni].ch[0]= set_(l, k, v);
  else nd[ni].ch[1]= set_(nd[ni].ch[1], k - ls, v);
  update(ni);
  return ni;
 }
 template <class F> static int mul_(int i, unsigned k, const F& f) {
  if(i < 0) {
   int xi= -i;
   if constexpr(PERSIST) {
    const int ni= new_leaf();
    lf[ni]= lf[xi];
    xi= ni;
   }
   lf[xi].a[k]= f(lf[xi].a[k]);
   if constexpr(MO) lf[xi].sum= fold_arr(lf[xi].a, lf[xi].len);
   return -xi;
  }
  int ni= i;
  if constexpr(PERSIST) ni= copy_node(i);
  const int l= nd[ni].ch[0];
  const unsigned ls= isz(l);
  if(k < ls) nd[ni].ch[0]= mul_(l, k, f);
  else nd[ni].ch[1]= mul_(nd[ni].ch[1], k - ls, f);
  update(ni);
  return ni;
 }
 static T prod_(int i, unsigned l, unsigned r) {
  if(l >= r) return M::ti();
  if(i < 0) return fold_arr(lf[-i].a + l, r - l);
  const int a= nd[i].ch[0], b= nd[i].ch[1];
  const unsigned asz= isz(a);
  if(l == 0 && r == isz(i)) return isum(i);
  if(r <= asz) return prod_(a, l, r);
  if(asz <= l) return prod_(b, l - asz, r - asz);
  return M::op(prod_(a, l, asz), prod_(b, 0, r - asz));
 }
 // 部分木 i の先頭 m 個の積。
 static T prefix_(int i, unsigned m) {
  if(m == 0) return M::ti();
  if(i < 0) return fold_arr(lf[-i].a, m);
  const int l= nd[i].ch[0];
  const unsigned ls= isz(l);
  if(m <= ls) return prefix_(l, m);
  return M::op(isum(l), prefix_(nd[i].ch[1], m - ls));
 }
 // 2 本の木の最長共通接頭辞。形がそろっている所は節ごとに飛ばし、そろわない所は先頭の積の二分探索で求める。
 static int lcp_pair(int i, int j) {
  using packed_sequence_internal::same_hash;
  if(i == j) return int(std::min(isz(i), isz(j)));
  if(!i || !j) return 0;
  if(i < 0 && j < 0) {
   const int xi= -i, yj= -j, m= int(std::min(lf[xi].len, lf[yj].len));
   int k= 0;
   while(k < m && same_hash<M, T>::call(lf[xi].a[k], lf[yj].a[k])) ++k;
   return k;
  }
  if(i > 0 && j > 0) {
   const int li= nd[i].ch[0], lj= nd[j].ch[0];
   const int si= isz(li), sj= isz(lj);
   if(si == sj) {
    const int k= lcp_pair(li, lj);
    if(k < si) return k;
    return si + lcp_pair(nd[i].ch[1], nd[j].ch[1]);
   }
  }
  const int lim= int(std::min(isz(i), isz(j)));
  auto eq= [&](int m) { return same_hash<M, T>::call(prefix_(i, (unsigned)m), prefix_(j, (unsigned)m)); };
  int ok= 0, ng= lim + 1;
  for(long long m= 1; m <= lim; m*= 2)
   if(!eq((int)m)) {
    ng= (int)m;
    break;
   } else ok= (int)m;
  while(ng - ok > 1) {
   const int m= (ok + ng) / 2;
   (eq(m) ? ok : ng)= m;
  }
  return ok;
 }
 template <class F> static int build_leaves(const F& at, int n) {
  const int nl= (n + CAP - 1) / CAP;
  std::vector<int> st(nl + 1);
  for(int j= 0; j <= nl; ++j) st[j]= std::min(j * CAP, n);
  if(nl >= 2 && st[nl] - st[nl - 1] < DD) st[nl - 1]= n - DD;  // 末尾の葉が短いときは、前の葉を縮めて D 個にする
  std::vector<int> ls(nl);
  for(int j= 0; j < nl; ++j) {
   const int li= new_leaf();
   Leaf& x= lf[li];
   for(int k= st[j]; k < st[j + 1]; ++k) x.a[k - st[j]]= at(k);
   x.len= (L8)(st[j + 1] - st[j]);
   if constexpr(MO) x.sum= fold_arr(x.a, st[j + 1] - st[j]);
   ls[j]= -li;
  }
  return build_tree(ls, 0, nl);
 }
 static int build_tree(const std::vector<int>& ls, int l, int r) {
  if(r - l == 1) return ls[l];
  const int m= (l + r) / 2;
  const int a= build_tree(ls, l, m), b= build_tree(ls, m, r);
  const int i= new_node();
  nd[i].ch[0]= a, nd[i].ch[1]= b, update(i);
  return i;
 }
 static void dump_(int i, std::vector<T>& out) {
  if(i < 0) {
   const int xi= -i;
   out.insert(out.end(), lf[xi].a, lf[xi].a + lf[xi].len);
   return;
  }
  dump_(nd[i].ch[0], out), dump_(nd[i].ch[1], out);
 }
 // 渡した根から届く節と葉に印を付け、置き場の前へ詰める。根の番号は書き換える。
 static void gc_roots(const std::vector<int*>& roots) {
  const std::size_t before= nd.size() * NODE_UNITS + lf.size() * LEAF_UNITS;
  std::vector<char> mi(nd.size()), ml(lf.size());
  std::vector<int> st;
  for(int* r: roots) st.push_back(*r);
  while(!st.empty()) {
   const int c= st.back();
   st.pop_back();
   if(c > 0) {
    if(mi[c]) continue;
    mi[c]= 1, st.push_back(nd[c].ch[0]), st.push_back(nd[c].ch[1]);
   } else if(c < 0) ml[-c]= 1;
  }
  std::vector<int> ni(nd.size()), nj(lf.size());
  int k= 1, kl= 1;
  for(std::size_t i= 1; i < nd.size(); ++i)
   if(mi[i]) ni[i]= k++;
  for(std::size_t i= 1; i < lf.size(); ++i)
   if(ml[i]) nj[i]= kl++;
  auto remap= [&](int c) { return c > 0 ? ni[c] : c < 0 ? -nj[-c] : 0; };
  for(std::size_t i= 1; i < nd.size(); ++i)
   if(mi[i]) {
    Node n= nd[i];
    n.ch[0]= remap(n.ch[0]), n.ch[1]= remap(n.ch[1]);
    nd[ni[i]]= n;
   }
  for(std::size_t i= 1; i < lf.size(); ++i)
   if(ml[i]) lf[nj[i]]= lf[i];
  nd.resize(k), lf.resize(kl);
  free_nd.clear(), free_lf.clear();
  for(int* r: roots) *r= remap(*r);
  const std::size_t live= nd.size() * NODE_UNITS + lf.size() * LEAF_UNITS;
  gc_at= std::max<std::size_t>(std::size_t(1) << 22, (2 * live > before ? 4 : 2) * live);
 }
 int root= 0;
 static PackedSequence of(int rt) {
  PackedSequence s;
  s.root= rt;
  return s;
 }
public:
 PackedSequence()= default;
 explicit PackedSequence(int n, const T& v= T()) {
  if(n > 0) root= build_leaves([&](int) { return v; }, n);
 }
 PackedSequence(const std::vector<T>& v) {
  if(!v.empty()) root= build_leaves([&](int i) { return v[i]; }, (int)v.size());
 }
 template <class It, std::enable_if_t<!std::is_integral_v<It>, int> = 0> PackedSequence(It bg, It ed) {
  const std::vector<T> v(bg, ed);
  if(!v.empty()) root= build_leaves([&](int i) { return v[i]; }, (int)v.size());
 }
 // 節と葉の置き場を先に取る (配列を作り直して写す分を省く)。
 static void reserve(std::size_t nodes, std::size_t leaves) { nd.reserve(nodes), lf.reserve(leaves); }
 int size() const { return int(isz(root)); }
 bool empty() const { return !root; }
 void clear() { root= 0; }
 std::pair<PackedSequence, PackedSequence> split(int k) const {
  if(k <= 0) return {PackedSequence(), of(root)};
  if(k >= size()) return {of(root), PackedSequence()};
  const auto [l, r]= split_(root, (unsigned)k);
  return {of(l), of(r)};
 }
 std::tuple<PackedSequence, PackedSequence, PackedSequence> split3(int a, int b) const {
  const auto [tmp, r]= split(b);
  const auto [l, c]= tmp.split(a);
  return {l, c, r};
 }
 PackedSequence& operator+=(const PackedSequence& rhs) { return root= merge(root, rhs.root), *this; }
 PackedSequence operator+(const PackedSequence& rhs) const { return of(merge(root, rhs.root)); }
 void insert(int k, const T& v) {
  const auto [l, r]= split(k);
  root= merge(merge(l.root, make_leaf1(v)), r.root);
 }
 void push_back(const T& v) { root= merge(root, make_leaf1(v)); }
 void push_front(const T& v) { root= merge(make_leaf1(v), root); }
 T erase(int k) {
  const auto [l, tmp]= split(k);
  const auto [t, r]= tmp.split(1);
  const T v= get_(t.root, 0);
  release(t.root);
  root= merge(l.root, r.root);
  return v;
 }
 T pop_back() { return erase(size() - 1); }
 T pop_front() { return erase(0); }
 T get(int k) const { return get_(root, (unsigned)k); }
 T operator[](int k) const { return get_(root, (unsigned)k); }
 void set(int k, const T& v) { root= set_(root, (unsigned)k, v); }
 // k 番目を op(今の値, v) にする。
 void mul(int k, const T& v) {
  static_assert(MO, "mul はモノイドがあるときだけ");
  root= mul_(root, (unsigned)k, [&](const T& x) { return M::op(x, v); });
 }
 T prod(int l, int r) const {
  static_assert(MO, "prod はモノイドがあるときだけ");
  if(l >= r) return M::ti();
  return prod_(root, (unsigned)l, (unsigned)r);
 }
 T all_prod() const {
  static_assert(MO, "all_prod はモノイドがあるときだけ");
  return root ? isum(root) : M::ti();
 }
 std::vector<T> dump() const {
  std::vector<T> out;
  out.reserve(size());
  if(root) dump_(root, out);
  return out;
 }
 // 永続のとき、置き場が前の gc のあとに生きていた量の 2 倍 (半分より多くが生き残ったときは 4 倍、少なくとも 2^22 を 16 byte と
 // 数えた量) まで伸びたら真。
 static bool pool_empty() { return PERSIST && nd.size() * NODE_UNITS + lf.size() * LEAF_UNITS >= gc_at; }
 // 渡した版から届く節と葉だけを残して置き場を詰める。渡さなかった木は使えなくなる。
 static void gc(std::vector<PackedSequence>& vs) {
  std::vector<int*> rs;
  rs.reserve(vs.size());
  for(auto& v: vs) rs.push_back(&v.root);
  gc_roots(rs);
 }
 template <class... Ps> static void gc(PackedSequence& v, Ps&... vs) {
  std::vector<int*> rs{&v.root, &vs.root...};
  gc_roots(rs);
 }
 // ハッシュのモノイドを載せたときの比べる口。ハッシュの値が同じかを M::same(T, T) か T の == で見る。
 // s[a, a + len) と s[b, b + len) が等しいか。
 bool equal(int a, int b, int len) const {
  static_assert(MO, "equal はモノイドがあるときだけ");
  if(len == 0) return true;
  using packed_sequence_internal::same_hash;
  return same_hash<M, T>::call(prod(a, a + len), prod(b, b + len));
 }
 // s[l1, r1) と s[l2, r2) が等しいか。
 bool equal(int l1, int r1, int l2, int r2) const {
  return r1 - l1 == r2 - l2 && equal(l1, l2, r1 - l1);
 }
 // 2 つの木 (版) が等しいか。根の積を比べるので O(1)。
 bool equal(const PackedSequence& o) const {
  static_assert(MO, "equal はモノイドがあるときだけ");
  using packed_sequence_internal::same_hash;
  return root == o.root || (size() == o.size() && same_hash<M, T>::call(all_prod(), o.all_prod()));
 }
 // s[a, n) と s[b, n) の最長共通接頭辞の長さ。長さを倍にして範囲を絞ってから二分探索する (O(log^2 n))。
 int lcp(int a, int b) const { return lcp(a, size(), b, size()); }
 // s[l1, r1) と s[l2, r2) の最長共通接頭辞の長さ。O(log^2 n)。
 int lcp(int l1, int r1, int l2, int r2) const {
  static_assert(MO, "lcp はモノイドがあるときだけ");
  const int lim= std::min(r1 - l1, r2 - l2);
  if(lim <= 0) return 0;
  if(l1 == l2) return lim;
  using packed_sequence_internal::same_hash;
  auto eq= [&](int m) { return same_hash<M, T>::call(prod(l1, l1 + m), prod(l2, l2 + m)); };
  int ok= 0, ng= lim + 1;
  for(long long m= 1; m <= lim; m*= 2) {
   if(!eq((int)m)) {
    ng= (int)m;
    break;
   }
   ok= (int)m;
  }
  while(ng - ok > 1) {
   const int m= (ok + ng) / 2;
   (eq(m) ? ok : ng)= m;
  }
  return ok;
 }
 // s[l1, r1) と s[l2, r2) の最長共通接頭辞の長さを、2 つの区間を切り出して 2 本の木を同時に降りて求める。
 // 共有している節は一度に飛ばすので、版どうしの比較では二分探索より速いことが多い。永続のときだけ。
 int lcp_descent(int l1, int r1, int l2, int r2) const {
  static_assert(MO, "lcp_descent はモノイドがあるときだけ");
  static_assert(PERSIST, "lcp_descent は永続のときだけ");
  const int lim= std::min(r1 - l1, r2 - l2);
  if(lim <= 0 || l1 == l2) return std::max(lim, 0);
  const auto [pa, a, qa]= split3(l1, r1);
  const auto [pb, b, qb]= split3(l2, r2);
  return std::min(lcp_pair(a.root, b.root), lim);
 }
 // 2 つの木 (版) の最長共通接頭辞の長さ。
 int lcp(const PackedSequence& o) const { return lcp(0, size(), 0, o.size()); }
 // s[l1, r1) と s[l2, r2) の辞書順の大小。前が小さければ負、等しければ 0、大きければ正。
 // lt は 1 要素の値の大小で、既定は std::less<T>。ハッシュのモノイドでは h を比べる関数を渡す。
 template <class Lt= std::less<T>> int compare(int l1, int r1, int l2, int r2, Lt lt= {}) const {
  const int n1= r1 - l1, n2= r2 - l2, m= std::min(n1, n2);
  const int k= lcp(l1, r1, l2, r2);
  if(k == m) return (n1 > n2) - (n1 < n2);
  return lt(get_(root, (unsigned)(l1 + k)), get_(root, (unsigned)(l2 + k))) ? -1 : 1;
 }
 template <class Lt= std::less<T>> int compare(const PackedSequence& o, Lt lt= {}) const {
  return compare(0, size(), 0, o.size(), lt);
 }
};


namespace rope_compare {
// monoid::PolyHash61 の値は == を持たないので、同じハッシュかを答える same を足した薄い型を載せる。
struct Hash: monoid::PolyHash61 {
  static bool same(const T &a, const T &b) { return a.h == b.h && a.p == b.p; }
};
}  // namespace rope_compare

struct Solver {
  using P = PackedSequence<rope_compare::Hash, true, 4>;
  P s;
  int m;
  static bool less(const rope_compare::Hash::T &x, const rope_compare::Hash::T &y) { return x.h < y.h; }
  explicit Solver(const string &t, int mm) : m(mm) {
    vector<rope_compare::Hash::T> v(t.size());
    for (size_t i = 0; i < t.size(); ++i) v[i] = rope_compare::Hash::from_char(t[i]);
    s = P(v.begin(), v.end());
  }
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    if (s.size() > m) s = s.split(m).first;
    if (P::pool_empty()) P::gc(s);
  }
  int compare(int a, int b, int c, int d) { return s.compare(a, b, c, d, less); }
};

