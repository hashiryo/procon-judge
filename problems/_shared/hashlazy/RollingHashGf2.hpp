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
#include "neo/base/core/algebra/GF2p64.hpp"
#include "neo/base/core/util/mmap_alloc.hpp"
// 体 GF(2^64) の多項式のローリングハッシュ (仮名 RollingHashGf2)。写し元は NeoLibrary の
// neo/base/ds/string/RollingHash.hpp で、体の掛け算は neo/base/core/algebra/GF2p64.hpp の gf2p64_internal::mul
// (キャリーなしの積と、x^64 + x^4 + x^3 + x + 1 での折り返し) を使い、足し算と引き算は XOR にする。
// 口は写し元と同じで、include と型の名前を替えるだけで差し替えられる。値は 64 bit の体の元で、== で比べる。
// 基数 B は 0 でない元をプロセスごとに乱択する。1 回の比べで誤る確率は、長さを L として L / 2^64 ほど (体なので、
// 長さ L の 0 でない多項式の根は高々 L - 1 個)。2^64 で割った余りの方式を破る Thue–Morse 列の攻撃は効かない。
// STEP = 1 は 1 文字ずつ、STEP = 2 は 2 文字ずつ表を作る (128 bit の積を 2 つ XOR してから 1 回だけ折り返す)。
namespace rolling_hash_gf2_internal {
using u64= std::uint64_t;
[[gnu::always_inline]] inline u64 mul(u64 a, u64 b) { return gf2p64_internal::mul(a, b); }
[[gnu::always_inline]] inline u64 add(u64 a, u64 b) { return a ^ b; }
[[gnu::always_inline]] inline u64 sub(u64 a, u64 b) { return a ^ b; }
// 2 つのキャリーなしの積 a b と c d を XOR してから、gf2p64_internal::mul と同じ折り返しを 1 回だけする。
[[gnu::always_inline]] inline u64 mul_add(u64 a, u64 b, u64 c, u64 d) {
 __m128i v= _mm_clmulepi64_si128(_mm_cvtsi64_si128(a), _mm_cvtsi64_si128(b), 0);
 v= _mm_xor_si128(v, _mm_clmulepi64_si128(_mm_cvtsi64_si128(c), _mm_cvtsi64_si128(d), 0));
 static constexpr unsigned char RED[]= {0, 27, 45, 54, 90, 65, 119, 108};
 const u64 h= v[1], e= h ^ (h << 1);
 return v[0] ^ RED[h >> 60] ^ e ^ (e << 3);
}
// 0 でない体の元を乱択する。
inline u64 base() {
 static const u64 B= [] {
  std::random_device rd;
  u64 z= (u64(rd()) << 32 | rd()) ^ u64(std::chrono::steady_clock::now().time_since_epoch().count());
  z= (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z= (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  z^= z >> 31;
  return z ? z : 1;
 }();
 return B;
}
inline u64 power(u64 k) {
 u64 r= 1, b= base();
 for(; k; k>>= 1, b= mul(b, b))
  if(k & 1) r= mul(r, b);
 return r;
}
}
template <int STEP> class RollingHashGf2Impl {
 using u64= std::uint64_t;
 int n= 0;
 std::vector<u64, alloc_internal::MmapAlloc<u64>> h, pw;
 static std::size_t at(int i) { return std::size_t(i) + (std::size_t(i) >> 9); }
 template <class F> void build(F&& val) {
  using namespace rolling_hash_gf2_internal;
  const u64 B= base();
  h.resize(at(n) + 1), pw.resize(n + 1);
  h[0]= 0, pw[0]= 1;
  u64 x= 0;
  int i= 0;
  if constexpr(STEP == 2) {
   const u64 B2= mul(B, B);
   for(; i + 1 < n; i+= 2) {
    h[at(i + 1)]= mul(x, B) ^ val(i);
    x= mul_add(x, B2, val(i), B) ^ val(i + 1), h[at(i + 2)]= x;
    pw[i + 1]= mul(pw[i], B), pw[i + 2]= mul(pw[i], B2);
   }
  }
  for(; i < n; ++i) x= mul(x, B) ^ val(i), h[at(i + 1)]= x, pw[i + 1]= mul(pw[i], B);
 }
public:
 RollingHashGf2Impl()= default;
 explicit RollingHashGf2Impl(const std::string& s): n(s.size()) {
  build([&](int i) { return u64((unsigned char)s[i]); });
 }
 template <class T> explicit RollingHashGf2Impl(const std::vector<T>& s): n(s.size()) {
  build([&](int i) { return u64(s[i]); });
 }
 int size() const { return n; }
 // 基数 B。プロセスごとに乱択した 0 でない体の元で、すべてのインスタンスで同じ。
 static std::uint64_t base() { return rolling_hash_gf2_internal::base(); }
 // s[l, r) のハッシュ。0 <= l <= r <= n。
 [[gnu::always_inline]] u64 get(int l, int r) const {
  using namespace rolling_hash_gf2_internal;
  return h[at(r)] ^ mul(h[at(l)], pw[r - l]);
 }
 // s[a, a + len) と s[b, b + len) が等しいか。a + len <= n、b + len <= n。
 [[gnu::always_inline]] bool equal(int a, int b, int len) const {
  using namespace rolling_hash_gf2_internal;
  return (h[at(a + len)] ^ h[at(b + len)]) == mul(h[at(a)] ^ h[at(b)], pw[len]);
 }
 // s[l1, r1) と s[l2, r2) が等しいか。0 <= l1 <= r1 <= n、0 <= l2 <= r2 <= n。SuffixLCP と同じ名前と意味の口。
 [[gnu::always_inline]] bool equal(int l1, int r1, int l2, int r2) const {
  using namespace rolling_hash_gf2_internal;
  const int len= r1 - l1;
  return len == r2 - l2 && (h[at(r1)] ^ h[at(r2)]) == mul(h[at(l1)] ^ h[at(l2)], pw[len]);
 }
 // 部分列の参照。元のインスタンスより長く生きられない。基数はすべてのインスタンスで同じなので、別のインスタンスの部分列どうしも
 // 比べられる。== は長さも比べる。1 文字のハッシュは文字の値そのものなので、< は最初に違う項の値の順で比べられる。
 struct Sub {
  const RollingHashGf2Impl* p;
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
  using namespace rolling_hash_gf2_internal;
  const int lim= std::min(a.n, b.n);
  if(a.p == b.p && a.b == b.b) return lim;
  const u64 d= a.p->h[at(a.b)] ^ b.p->h[at(b.b)];
  auto eq= [&](int m) { return (a.p->h[at(a.b + m)] ^ b.p->h[at(b.b + m)]) == mul(d, a.p->pw[m]); };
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
 // 辞書順。最初に違う項の値で比べる (1 文字のハッシュは文字の値そのもの)。
 friend bool operator<(const Sub& a, const Sub& b) {
  const int k= common_prefix(a, b);
  return k == std::min(a.n, b.n) ? a.n < b.n : a.p->get(a.b + k, a.b + k + 1) < b.p->get(b.b + k, b.b + k + 1);
 }
 // s[a, n) と s[b, n) の最長共通接頭辞の長さ。1、2、4、... と長さを倍にして範囲を絞ってから二分探索する。
 int lcp(int a, int b) const {
  using namespace rolling_hash_gf2_internal;
  const int lim= n - std::max(a, b);
  if(a == b) return lim;
  const u64 d= h[at(a)] ^ h[at(b)];
  auto eq= [&](int m) { return (h[at(a + m)] ^ h[at(b + m)]) == mul(d, pw[m]); };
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
 int lcp(int l1, int r1, int l2, int r2) const {
  using namespace rolling_hash_gf2_internal;
  const int lim= std::min(r1 - l1, r2 - l2);
  if(l1 == l2) return lim;
  const u64 d= h[at(l1)] ^ h[at(l2)];
  auto eq= [&](int m) { return (h[at(l1 + m)] ^ h[at(l2 + m)]) == mul(d, pw[m]); };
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
 // s[l1, r1) と s[l2, r2) の辞書順の大小。前が小さければ負、等しければ 0、大きければ正。
 int compare(int l1, int r1, int l2, int r2) const {
  const int a= r1 - l1, b= r2 - l2, m= std::min(a, b), k= lcp(l1, r1, l2, r2);
  if(k == m) return (a > b) - (a < b);
  return get(l1 + k, l1 + k + 1) < get(l2 + k, l2 + k + 1) ? -1 : 1;
 }
 // 文字列 t のハッシュ (get と同じ基数)。
 static u64 hash(const std::string& t) {
  using namespace rolling_hash_gf2_internal;
  const u64 B= base();
  u64 x= 0;
  int i= 0;
  const int m= int(t.size());
  if constexpr(STEP == 2) {
   const u64 B2= mul(B, B);
   for(; i + 1 < m; i+= 2) x= mul_add(x, B2, u64((unsigned char)t[i]), B) ^ u64((unsigned char)t[i + 1]);
  }
  for(; i < m; ++i) x= mul(x, B) ^ u64((unsigned char)t[i]);
  return x;
 }
 template <class T> static u64 hash(const std::vector<T>& t) {
  using namespace rolling_hash_gf2_internal;
  const u64 B= base();
  u64 x= 0;
  int i= 0;
  const int m= int(t.size());
  if constexpr(STEP == 2) {
   const u64 B2= mul(B, B);
   for(; i + 1 < m; i+= 2) x= mul_add(x, B2, u64(t[i]), B) ^ u64(t[i + 1]);
  }
  for(; i < m; ++i) x= mul(x, B) ^ u64(t[i]);
  return x;
 }
 // ハッシュ x の文字列の後ろに、ハッシュ y で長さ len_y の文字列をつないだもののハッシュ。O(log len_y)。
 static u64 concat(u64 x, u64 y, std::size_t len_y) {
  using namespace rolling_hash_gf2_internal;
  return mul(x, power(len_y)) ^ y;
 }
};
using RollingHashGf2= RollingHashGf2Impl<1>;
using RollingHashGf2Pair= RollingHashGf2Impl<2>;
