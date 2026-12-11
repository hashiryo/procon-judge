#pragma once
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
#include "neo/base/core/util/mmap_alloc.hpp"
// 法 2^61 - 1 の多項式のローリングハッシュで、掛け算の最後の剰余を省く版 (仮名 RollingHashLazy)。写し元は NeoLibrary の
// neo/base/ds/string/RollingHash.hpp。口は写し元と同じで、include と型の名前を替えるだけで差し替えられる。
//
// 値の上限 (mul はそろっていない値を返し、mod が 1 段に 1 回だけそろえる)。
//   a, b < M = 2^61 - 1 のとき t = ab < M^2 < 2^122 で、t & M < 2^61、t >> 61 < 2^61 だから
//     mul(a, b) = (t & M) + (t >> 61) <= 2^62 - 2 = 2M。
//   c < M を足しても mul(a, b) + c < 3M < 2^63 で、64 bit に収まる。
//   2 文字ずつまとめる版は mul(x, B^2) + mul(c, B) + c' で、mul(c, B) <= M + 255、c, c' < M だから
//   全体で 4M + 254 < 8M。
//   mod(x) は 0 <= x < 8M = 2^64 - 8 のとき r = (x & M) + (x >> 61) <= M + 7 < 2M となり、
//   1 回の引き算で [0, M) に戻る。
//   部分文字列のハッシュは h[r] + 4M - mul(h[l], pw[r - l]) で、4M = 2^63 - 4 を足して負にならないようにしてから
//   mod を 1 回通す (全体で 5M 未満)。記事「安全で爆速な RollingHash の話」の「RollingHash に組み込む際に工夫すると
//   良いこと」の 2 つ (掛け算の剰余を遅らせる、引き算の前に法の倍数を足す) を入れた形。
// 表の h と pw は毎段そろえた値 [0, M) を持つ。基数は写し元と同じくプロセスごとに乱択し、すべてのインスタンスで同じものを使う。
// STEP = 1 は 1 文字ずつ、STEP = 2 は 2 文字ずつ表を作る (前の値を待つ段の数が半分になる)。
namespace rolling_hash_lazy_internal {
using u64= std::uint64_t;
constexpr u64 M= (u64(1) << 61) - 1;
constexpr u64 POSITIVIZER= M * 4;
// a, b < M の積を 128 bit で取り、2^61 で折り返しただけの値 (<= 2M)。そろっていない。
[[gnu::always_inline]] inline u64 mul(u64 a, u64 b) {
 const unsigned __int128 t= (unsigned __int128)a * b;
 return (u64(t) & M) + u64(t >> 61);
}
// 0 <= x < 8M の値を折り返し 1 回と引き算 1 回で [0, M) にそろえる。
[[gnu::always_inline]] inline u64 mod(u64 x) {
 const u64 r= (x & M) + (x >> 61);
 return r >= M ? r - M : r;
}
[[gnu::always_inline]] inline u64 add(u64 a, u64 b) { return mod(a + b); }
[[gnu::always_inline]] inline u64 sub(u64 a, u64 b) { return a >= b ? a - b : a + M - b; }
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
 for(; k; k>>= 1, b= mod(mul(b, b)))
  if(k & 1) r= mod(mul(r, b));
 return r;
}
}
template <int STEP> class RollingHashLazyImpl {
 using u64= std::uint64_t;
 int n= 0;
 std::vector<u64, alloc_internal::MmapAlloc<u64>> h, pw;
 static std::size_t at(int i) { return std::size_t(i) + (std::size_t(i) >> 9); }
 template <class F> void build(F&& val) {
  using namespace rolling_hash_lazy_internal;
  const u64 B= base();
  h.resize(at(n) + 1), pw.resize(n + 1);
  h[0]= 0, pw[0]= 1;
  u64 x= 0;
  int i= 0;
  if constexpr(STEP == 2) {
   const u64 B2= mod(mul(B, B));
   for(; i + 1 < n; i+= 2) {
    h[at(i + 1)]= mod(mul(x, B) + val(i));
    x= mod(mul(x, B2) + mul(val(i), B) + val(i + 1)), h[at(i + 2)]= x;
    pw[i + 1]= mod(mul(pw[i], B)), pw[i + 2]= mod(mul(pw[i], B2));
   }
  }
  for(; i < n; ++i) x= mod(mul(x, B) + val(i)), h[at(i + 1)]= x, pw[i + 1]= mod(mul(pw[i], B));
 }
public:
 RollingHashLazyImpl()= default;
 explicit RollingHashLazyImpl(const std::string& s): n(s.size()) {
  build([&](int i) { return u64((unsigned char)s[i]); });
 }
 // 値は 2^61 - 1 で割った余りで比べる。
 template <class T> explicit RollingHashLazyImpl(const std::vector<T>& s): n(s.size()) {
  build([&](int i) { return u64(s[i]) % rolling_hash_lazy_internal::M; });
 }
 int size() const { return n; }
 // 基数 B。プロセスごとに乱択した値で、すべてのインスタンスで同じ。
 static std::uint64_t base() { return rolling_hash_lazy_internal::base(); }
 // s[l, r) のハッシュ。0 <= l <= r <= n。
 [[gnu::always_inline]] u64 get(int l, int r) const {
  using namespace rolling_hash_lazy_internal;
  return mod(h[at(r)] + POSITIVIZER - mul(h[at(l)], pw[r - l]));
 }
 // s[a, a + len) と s[b, b + len) が等しいか。a + len <= n、b + len <= n。
 [[gnu::always_inline]] bool equal(int a, int b, int len) const {
  using namespace rolling_hash_lazy_internal;
  return rolling_hash_lazy_internal::sub(h[at(a + len)], h[at(b + len)]) == rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(rolling_hash_lazy_internal::sub(h[at(a)], h[at(b)]), pw[len]));
 }
 // s[l1, r1) と s[l2, r2) が等しいか。0 <= l1 <= r1 <= n、0 <= l2 <= r2 <= n。SuffixLCP と同じ名前と意味の口。
 [[gnu::always_inline]] bool equal(int l1, int r1, int l2, int r2) const {
  using namespace rolling_hash_lazy_internal;
  const int len= r1 - l1;
  return len == r2 - l2 && rolling_hash_lazy_internal::sub(h[at(r1)], h[at(r2)]) == rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(rolling_hash_lazy_internal::sub(h[at(l1)], h[at(l2)]), pw[len]));
 }
 // 部分列の参照。元のインスタンスより長く生きられない。基数はすべてのインスタンスで同じなので、別のインスタンスの部分列どうしも
 // 比べられる。== は長さも比べる (値が 0 の項が先頭にあってもハッシュが変わらないため)。< は、最初に違う項の値を 2^61 - 1 で
 // 割った余りで比べる (char と unsigned char の列では元の値の順と同じ)。
 struct Sub {
  const RollingHashLazyImpl* p;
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
  using namespace rolling_hash_lazy_internal;
  const int lim= std::min(a.n, b.n);
  if(a.p == b.p && a.b == b.b) return lim;
  const u64 d= rolling_hash_lazy_internal::sub(a.p->h[at(a.b)], b.p->h[at(b.b)]);
  auto eq= [&](int m) { return rolling_hash_lazy_internal::sub(a.p->h[at(a.b + m)], b.p->h[at(b.b + m)]) == rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(d, a.p->pw[m])); };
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
  using namespace rolling_hash_lazy_internal;
  const int lim= n - std::max(a, b);
  if(a == b) return lim;
  const u64 d= rolling_hash_lazy_internal::sub(h[at(a)], h[at(b)]);
  auto eq= [&](int m) { return rolling_hash_lazy_internal::sub(h[at(a + m)], h[at(b + m)]) == rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(d, pw[m])); };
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
  using namespace rolling_hash_lazy_internal;
  const int lim= std::min(r1 - l1, r2 - l2);
  if(l1 == l2) return lim;
  const u64 d= rolling_hash_lazy_internal::sub(h[at(l1)], h[at(l2)]);
  auto eq= [&](int m) { return rolling_hash_lazy_internal::sub(h[at(l1 + m)], h[at(l2 + m)]) == rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(d, pw[m])); };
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
  using namespace rolling_hash_lazy_internal;
  const u64 B= base();
  u64 x= 0;
  int i= 0;
  const int m= int(t.size());
  if constexpr(STEP == 2) {
   const u64 B2= mod(mul(B, B));
   for(; i + 1 < m; i+= 2) x= mod(mul(x, B2) + mul(u64((unsigned char)t[i]), B) + u64((unsigned char)t[i + 1]));
  }
  for(; i < m; ++i) x= mod(mul(x, B) + u64((unsigned char)t[i]));
  return x;
 }
 template <class T> static u64 hash(const std::vector<T>& t) {
  using namespace rolling_hash_lazy_internal;
  const u64 B= base();
  u64 x= 0;
  int i= 0;
  const int m= int(t.size());
  if constexpr(STEP == 2) {
   const u64 B2= mod(mul(B, B));
   for(; i + 1 < m; i+= 2) x= mod(mul(x, B2) + mul(u64(t[i]) % M, B) + u64(t[i + 1]) % M);
  }
  for(; i < m; ++i) x= mod(mul(x, B) + u64(t[i]) % M);
  return x;
 }
 // ハッシュ x の文字列の後ろに、ハッシュ y で長さ len_y の文字列をつないだもののハッシュ。O(log len_y)。
 static u64 concat(u64 x, u64 y, std::size_t len_y) {
  using namespace rolling_hash_lazy_internal;
  return mod(mul(x, power(len_y)) + y);
 }
};
using RollingHashLazy= RollingHashLazyImpl<1>;
using RollingHashLazy2= RollingHashLazyImpl<2>;
