#pragma once
// 参照実装。submissions/lib-neo-wbt-hash.hpp を、そのときの NeoLibrary の WeightBalancedTree.hpp と PolyHash61.hpp ごと展開して固定したもの。
// 以後ライブラリを直しても期待出力が変わらない。
// NeoLibrary の neo/base/ds/seq/WeightBalancedTree.hpp (葉に 1 要素の重み平衡木、永続) に monoid::PolyHash61 を載せた提出。
// 葉に文字ではなくハッシュの値 (24 byte) を置く。lcp と compare は区間の積の二分探索をこのファイルに書く。
// コピー＆ペーストは split3 と merge で、切り捨ては split(m).first で行う。
#include <algorithm>
#include <string>
#include <tuple>
#include <vector>
#include <cstdint>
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
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
namespace alloc_internal {
// 以下、生の領域と huge page を頼む vector の allocator。境目 (THRESH) は huge page を頼む大きさで、口のテンプレート引数にする。
// 丸めは境目から決める。境目が 2 MB 未満なら長さを 2 MB の倍数にし (2 MB の huge page を 1 枚以上載せるため)、2 MB なら
// 4 KB の倍数にする。StaggerAlloc だけは、ずらした先頭を 2 MB 境界に切り下げて返すので、境目によらず長さを 2 MB の倍数にする。
// 0 で埋める領域 (ZERO) は Linux では mmap の 0 のページに頼り、2 MB 未満と mmap に失敗したときは calloc にする。
// 0 で埋めない領域は Linux では mmap に置き、2 MB 未満と mmap に失敗したときは new T[n] にする。
constexpr std::size_t HPAGE= std::size_t(1) << 21, PG= 4096;
template <std::size_t THRESH> constexpr std::size_t raw_round= THRESH < HPAGE ? HPAGE : PG;
#ifdef __linux__
// 2 MB 余分に mmap して 2 MB 境界に揃え、前後を munmap で切り、huge page を頼む。失敗したら nullptr を返す。
[[gnu::always_inline]] inline void* mmap_hpage(std::size_t len) {
 void* m= mmap(nullptr, len + HPAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
 if(m == MAP_FAILED) return nullptr;
 char *q= static_cast<char*>(m), *a= reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(q) + HPAGE - 1) & ~(HPAGE - 1));
 if(a != q) munmap(q, a - q);
 munmap(a + len, q + HPAGE - a);
 madvise(a, len, MADV_HUGEPAGE);
 return a;
}
#endif
// 1 本の mmap を切り分けて使う、T の n 個分の生の領域。先頭は 2 MB 境界に揃える。
template <class T= unsigned, bool ZERO= false, bool POPULATE= false, std::size_t THRESH= HPAGE>
class RawRegion {
public:
 T* p= nullptr;
#ifdef __linux__
 std::size_t mapped= 0;  // mmap で取った大きさ
#endif
private:
 void release() {
#ifdef __linux__
  if(mapped) {
   munmap(p, mapped);
   return;
  }
#endif
  if constexpr(ZERO) std::free(p);
  else delete[] p;
 }
public:
 RawRegion()= default;
 explicit RawRegion(std::size_t n) { allocate(n); }
 void allocate(std::size_t n) {
  const std::size_t bytes= n * sizeof(T);
#ifdef __linux__
  if(bytes >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t b= (bytes + R - 1) & ~(R - 1);
   if(void* a= mmap_hpage(b)) {
    if constexpr(POPULATE) madvise(a, b, 23);  // MADV_POPULATE_WRITE (Linux 5.14 から。古い kernel では何もしない)
    p= reinterpret_cast<T*>(a), mapped= b;
    return;
   }
  }
#endif
  if constexpr(ZERO) p= static_cast<T*>(std::calloc(bytes ? bytes : 1, 1));
  else p= new T[n];
 }
 ~RawRegion() { release(); }
 RawRegion(const RawRegion&)= delete;
 RawRegion& operator=(const RawRegion&)= delete;
 RawRegion(RawRegion&& o) noexcept: p(o.p) {
#ifdef __linux__
  mapped= o.mapped, o.mapped= 0;
#endif
  o.p= nullptr;
 }
 RawRegion& operator=(RawRegion&& o) noexcept {
  if(this != &o) {
   release();
   p= o.p, o.p= nullptr;
#ifdef __linux__
   mapped= o.mapped, o.mapped= 0;
#endif
  }
  return *this;
 }
 T* get() const { return p; }
};
// 2 MB 以上の確保を、Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む vector の allocator。境目と丸めは RawRegion と同じで、
// 2 MB 未満と Linux 以外は std::allocator<T> に任せる (alignas 付きの型は型の揃えになる)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAlloc {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAlloc<U, THRESH>;
 };
 MmapAlloc()= default;
 template <class U> MmapAlloc(const MmapAlloc<U, THRESH>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t bytes= (n * sizeof(T) + R - 1) & ~(R - 1);
   void* a= mmap_hpage(bytes);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(a);
  }
#endif
  return std::allocator<T>().allocate(n);
 }
 void deallocate(T* p, std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   munmap(p, (n * sizeof(T) + R - 1) & ~(R - 1));
   return;
  }
#endif
  std::allocator<T>().deallocate(p, n);
 }
 template <class U> bool operator==(const MmapAlloc<U, THRESH>&) const { return true; }
 template <class U> bool operator!=(const MmapAlloc<U, THRESH>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない MmapAlloc (どの要素も使う前に必ず書く配列用)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAllocNoInit: MmapAlloc<T, THRESH> {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAllocNoInit<U, THRESH>;
 };
 MmapAllocNoInit()= default;
 template <class U> MmapAllocNoInit(const MmapAllocNoInit<U, THRESH>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const MmapAllocNoInit<U, THRESH>&) const { return true; }
};
// 確保ごとに先頭をずらす vector の allocator。Tag ごとに数え方を分け、k 回目は (k mod 16) * (2048 + 64) byte ずらす。
// 同じ添字で引く配列がどれも 2 MB 境界から始まると、同じ添字の要素がキャッシュの同じ組を取り合うので、ずらす。
// ずらした分は 2 MB 未満なので、返すときは 2 MB 境界へ切り下げて先頭に戻す。
template <class Tag> inline unsigned stagger_count= 0;
template <class T, class Tag= void> struct StaggerAlloc {
 using value_type= T;
 static constexpr std::size_t STEP= 2048 + 64;
 template <class U> struct rebind {
  using other= StaggerAlloc<U, Tag>;
 };
 StaggerAlloc()= default;
 template <class U> StaggerAlloc(const StaggerAlloc<U, Tag>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   const std::size_t off= (stagger_count<Tag>++ % 16) * STEP, len= (n * sizeof(T) + off + HPAGE - 1) & ~(HPAGE - 1);
   void* a= mmap_hpage(len);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(static_cast<char*>(a) + off);
  }
#endif
  return static_cast<T*>(::operator new(n * sizeof(T)));
 }
 void deallocate(T* p, [[maybe_unused]] std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   char* a= reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(p) & ~std::uintptr_t(HPAGE - 1));
   munmap(a, (n * sizeof(T) + (reinterpret_cast<char*>(p) - a) + HPAGE - 1) & ~(HPAGE - 1));
   return;
  }
#endif
  ::operator delete(p);
 }
 template <class U> bool operator==(const StaggerAlloc<U, Tag>&) const { return true; }
 template <class U> bool operator!=(const StaggerAlloc<U, Tag>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない StaggerAlloc (待ち行列や印の配列用)。
template <class T, class Tag= void> struct StaggerAllocNoInit: StaggerAlloc<T, Tag> {
 using value_type= T;
 template <class U> struct rebind {
  using other= StaggerAllocNoInit<U, Tag>;
 };
 StaggerAllocNoInit()= default;
 template <class U> StaggerAllocNoInit(const StaggerAllocNoInit<U, Tag>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const StaggerAllocNoInit<U, Tag>&) const { return true; }
};
// 0 で埋まった bytes byte の領域を取る。2 MB 以上なら Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼み、mapped を true にする。
inline void* alloc_zero(std::size_t bytes, bool& mapped) {
 mapped= false;
#ifdef __linux__
 if(bytes >= HPAGE) {
  if(void* a= mmap_hpage(bytes)) {
   mapped= true;
   return a;
  }
 }
#endif
 return std::calloc(bytes, 1);
}
inline void free_zero(void* p, [[maybe_unused]] std::size_t bytes, [[maybe_unused]] bool mapped) {
#ifdef __linux__
 if(mapped) {
  munmap(p, bytes);
  return;
 }
#endif
 std::free(p);
}
#ifdef __linux__
// [p, p + bytes) の内側にある 2 MB の区切りに huge page を頼み、ページの区切りをまとめて用意させる。
[[gnu::always_inline]] inline void madvise_huge_populate(void* p, std::size_t bytes) {
 const std::uintptr_t s= reinterpret_cast<std::uintptr_t>(p), e= s + bytes;
 const std::uintptr_t hs= (s + HPAGE - 1) & ~(HPAGE - 1), he= e & ~(HPAGE - 1);
 if(hs < he) madvise(reinterpret_cast<void*>(hs), he - hs, MADV_HUGEPAGE);
 const std::uintptr_t ps= (s + PG - 1) & ~(PG - 1), pe= e & ~(PG - 1);
 if(ps < pe) madvise(reinterpret_cast<void*>(ps), pe - ps, 23);  // MADV_POPULATE_WRITE
}
#endif
// v に n 個分の領域を取り (中身はまだ書かない)、Linux ではその領域のページに huge page を頼む。vector の領域は 2 MB 境界から始まるとは
// 限らないので、huge page に載るのは領域の内側にある 2 MB の区切りだけになる。
template <class T> inline void reserve_huge(std::vector<T>& v, std::size_t n) {
 v.reserve(n);
#ifdef __linux__
 const std::uintptr_t b= reinterpret_cast<std::uintptr_t>(v.data()) & ~std::uintptr_t(4095), e= (reinterpret_cast<std::uintptr_t>(v.data() + n) + 4095) & ~std::uintptr_t(4095);
 if(b < e) madvise(reinterpret_cast<void*>(b), e - b, MADV_HUGEPAGE);
#endif
}
// 長さ n の返す列。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に huge page を頼み、ページの境界に揃った中の部分を
// まとめて用意させてから 0 で埋める (返す vector は std::allocator で確保するしかないので、この順にする)。
template <class T> std::vector<T> make_huge_vector(std::size_t n) {
 std::vector<T> v;
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) {
  v.reserve(n);
  madvise_huge_populate(v.data(), n * sizeof(T));
 }
#endif
 v.resize(n);
 return v;
}
// 容量 n、長さ 0 の返す列 (n 個まで push_back で詰める用)。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に
// huge page を頼み、ページの境界に揃った中の部分をまとめて用意させる。
template <class T> std::vector<T> make_huge_reserved(std::size_t n) {
 std::vector<T> v;
 v.reserve(n);
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) madvise_huge_populate(v.data(), n * sizeof(T));
#endif
 return v;
}
}  // namespace alloc_internal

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
}
class RollingHash {
 using u64= std::uint64_t;
 int n= 0;
 std::vector<u64, alloc_internal::MmapAlloc<u64>> h, pw;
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
 // 基数 B。プロセスごとに乱択した値で、すべてのインスタンスで同じ。
 static std::uint64_t base() { return rolling_hash_internal::base(); }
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
// 基数は RollingHash::base() (プロセスごとの乱択の値) を使うので、SegmentTree に載せたときの区間 [l, r) の h は、同じ列を RollingHash に
// 渡した get(l, r) の値と一致する。値の型 T は == を持つ。
// hr は区間を逆から読んだハッシュで、回文の判定に使える (区間 [l, m) の h と区間 [m2, r) の hr を比べる)。
// 1 文字の書き換えは SegmentTree::set で、そのあとの部分列の比較は prod で O(log n)。
// SegmentTree は値が 24 byte なので二分木の汎用の形で受ける。
// 永続文字列 PersistentString は、この基数を共有した同じ形のハッシュを内部に持つ。
namespace monoid {
struct PolyHash61 {
 static constexpr std::uint64_t MOD= (std::uint64_t(1) << 61) - 1;
 struct T {
  std::uint64_t h, hr, p;
  bool operator==(const T& o) const { return h == o.h && hr == o.hr && p == o.p; }
 };
 static constexpr T ti() { return {0, 0, 1}; }
 [[gnu::always_inline]] static std::uint64_t mul(std::uint64_t a, std::uint64_t b) {
  const unsigned __int128 t= (unsigned __int128)a * b;
  const std::uint64_t r= (std::uint64_t(t) & MOD) + std::uint64_t(t >> 61);
  return r >= MOD ? r - MOD : r;
 }
 [[gnu::always_inline]] static std::uint64_t add(std::uint64_t a, std::uint64_t b) {
  const std::uint64_t r= a + b;
  return r >= MOD ? r - MOD : r;
 }
 [[gnu::always_inline]] static std::uint64_t sub(std::uint64_t a, std::uint64_t b) { return a >= b ? a - b : a + MOD - b; }
 [[gnu::always_inline]] static T op(T a, T b) { return {add(mul(a.h, b.p), b.h), add(mul(b.hr, a.p), a.hr), mul(a.p, b.p)}; }
 // 1 項だけの値。ハッシュは v を法で割った余り、後ろ向きも同じ、基数の長さ乗は基数。
 // 文字列の文字 c は from_char(c)、std::vector<T> の値は single(v) で作る。
 [[gnu::always_inline]] static T single(std::uint64_t v) {
  const std::uint64_t x= v % MOD;
  return {x, x, RollingHash::base()};
 }
 [[gnu::always_inline]] static T from_char(char c) { return single(std::uint64_t((unsigned char)c)); }
};
}

#include <algorithm>
#include <cstddef>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include <type_traits>
// ライブラリが受ける構造 (値の型と static 関数を並べた struct) の判定。名前は族ごとに決める。
//   Semigroup:    using T と op(T, T) (単位元の要らない族。SparseTable など)
//   Monoid:       Semigroup と ti() (演算が 1 つの族)
//   Action:       using T、using E、mp(T&, E)、cp(E&, E) (遅延セグメント木の作用)
//   ActionLen:    mp(T&, E, int) の形 (作用が区間の長さを受ける。Euler Tour Tree と部分木の遅延用)
//   Commutative:  using commute (可換であることの印)
//   Idempotent:   using idempotent (冪等であることの印。op(a, a) = a)
//   Group:        Monoid と inv(a) (群。逆元を持つモノイド)
//   Semiring:     using T と zero()、one()、add(T, T)、mul(T, T) (半環)
//   Ring:         Semiring と sub(T, T) (環)
//   FloatingValue: using T の T が浮動小数点の型 (T を持たなければ偽)
// 受ける範囲は、今の SegmentTree などの std::void_t と decltype(&M::op) の特殊化と同じにする。関数を呼ぶ式
// (requires(typename M::T a) { M::op(a, a); }) では書かない。&M::op で、名前が 1 つの関数に決まることまで見る。
// 構造 M から値の型 T と作用の型 E を取り出す ValueOf と ActionOf もここに置く。M が T (E) を持たなければ、
// 値の型は M 自身 (int などの型を値として渡す口)、作用の型は char (作用なしの印) になる。
// 作用を当てる呼び方 (mp の 4 つの形) は apply_action にそろえる。偽を返したら節に収まらなかった (Beats)。
template <class M>
concept Semigroup= requires {
 typename M::T;
 &M::op;
};
template <class M>
concept Monoid= Semigroup<M> && requires {
 &M::ti;
};
template <class M>
concept Semiring= requires {
 typename M::T;
 &M::add;
 &M::mul;
 &M::zero;
 &M::one;
};
template <class M>
concept Ring= Semiring<M> && requires {
 &M::sub;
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
// M::T が浮動小数点の型か。M が型 T を持たない (int などの型を値として渡す口) ときは偽。
template <class M, class= void>
struct FloatingValueV: std::false_type {};
template <class M>
struct FloatingValueV<M, std::void_t<typename M::T>>: std::is_floating_point<typename M::T> {};
template <class M>
concept FloatingValue= FloatingValueV<M>::value;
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

// 列の重み平衡木 (今の Library の WeightBalancedTree の中身を写したもの)。値は葉にだけ持ち、左右の葉の数の比を 4 以下に保つ。
// split と併合は、重い方の背を下りて回転 1 回で直す join で書く。構造体 M の決まりは SegmentTree と同じで、モノイドは T、ti、op、
// 作用は E、mp、cp (mp は区間の長さを受けてもよい)。M の代わりに int などの型を渡すと値を並べるだけの列になる。REV で反転を
// 選び、可換でないモノイドを反転するときは逆順の積も持つ (M に using commute = void を書くと省く)。
// PERSIST が真なら永続で、どの操作も道の上の節を写して新しい根を作るので、木の値を写せば版の写しになる。永続しないときは節を
// その場で書き換え、木の値を写すと同じ木を指すだけになる (切ったり併合したりしたあとは元の値を使わない)。
// - 同じ型の木は節の置き場を共有するので、別の木どうしで切り貼りできる。置き場は伸びる配列で、1 MB 以上は 2 MB 境界に置いて
//   huge page を頼む (Linux のみ)。永続では操作のたびに節を新しく作るので、全体の大きさが分かれば reserve で先に取ると、配列を
//   作り直して写す分を省ける (procon-judge の aoj-3024 で、先に取らないと今の Library の 1.17 倍、取ると並んだ)。
// - 永続のときは、pool_empty() が置き場の伸び (前の gc で生きていた節の 2 倍、少なくとも 2^22 個) を知らせ、gc(版の列) が渡した
//   版から届く節に印を付けて置き場の前へ詰め、版の根を書き換える。版どうしで共有する節は共有したまま残り、渡さなかった木は
//   使えなくなる。詰める前の半分より多くが生き残ったとき (版を全部残す使い方など) は、次までの伸びを 4 倍に広げる (procon-judge
//   の yosupo-persistent-queue で、2 倍のままだと gc が時間の半分を占めた)。永続しないときは、split で外れた節と消した葉を使い回すので gc は要らない (pool_empty() は偽を返す)。
// - 遅延の印 (作用と反転) は葉の数の上位 2 bit に置く。区間の積と 1 点の取得は、遅延を配らずに根から合わせて下りるので、永続の
//   ときにも節を写さない。
namespace weight_balanced_tree_internal {
// モノイド、作用、可換の判定は neo/base/core/algebra/concepts.hpp (Monoid、Action、Commutative)。
// 値の型と作用の型は ValueOf と ActionOf から取る。
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。
}  // namespace weight_balanced_tree_internal
template <class M, bool REV= false, bool PERSIST= false> class WeightBalancedTree {
 using T= typename ValueOf<M>::type;
 using E= typename ActionOf<M>::type;
 static constexpr bool MO= Monoid<M>, AC= Action<M>;
 static constexpr bool RS= MO && REV && !Commutative<M>;  // 逆順の積も持つ
 static constexpr bool FL= AC || REV;  // 葉の数の上位 bit に遅延の印を置く
 static constexpr unsigned LZ= 0x80000000u, TG= 0x40000000u, SZ= 0x3fffffffu;
 using S= std::conditional_t<MO, T, char>;
 using SR= std::conditional_t<RS, T, char>;
 using EA= std::conditional_t<AC, E, char>;
 struct Node {
  int ch[2];    // 正なら内側の節、負なら葉 (値は nl[-c])
  unsigned sz;  // 葉の数。FL なら上位 2 bit が作用 (LZ) と反転 (TG) の印 (子へ配る分で、自分の sum と rsum には当ててある)
  S sum;
  SR rsum;
  EA laz;
 };
 template <class U> using Vec= std::vector<U, alloc_internal::Alloc<U>>;
 static inline Vec<Node> nm= Vec<Node>(1);  // 0 は空の木
 static inline Vec<T> nl= Vec<T>(1);
 static inline std::vector<int> free_nm, free_nl;
 static inline std::size_t gc_at= std::size_t(1) << 22;
 static unsigned msize(int i) {
  if constexpr(FL) return nm[i].sz & SZ;
  else return nm[i].sz;
 }
 static unsigned size(int i) { return i < 0 ? 1 : msize(i); }
 static T sum(int i) { return i < 0 ? nl[-i] : T(nm[i].sum); }
 static T rsum(int i) {
  if constexpr(RS) return i < 0 ? nl[-i] : T(nm[i].rsum);
  else return sum(i);
 }
 static int new_node() {
  if constexpr(!PERSIST)
   if(!free_nm.empty()) {
    const int i= free_nm.back();
    free_nm.pop_back();
    return i;
   }
  nm.emplace_back();
  return int(nm.size() - 1);
 }
 static int copy_node(int i) {
  const Node n= nm[i];
  const int j= new_node();
  nm[j]= n;
  return j;
 }
 static int new_leaf(T v) {
  if constexpr(!PERSIST)
   if(!free_nl.empty()) {
    const int i= free_nl.back();
    free_nl.pop_back();
    nl[i]= v;
    return -i;
   }
  nl.push_back(v);
  return -int(nl.size() - 1);
 }
 static void release(int c) {
  if constexpr(!PERSIST) {
   if(c > 0) free_nm.push_back(c);
   else if(c < 0) free_nl.push_back(-c);
  }
 }
 // 子から求め直す。SIZE が真なら葉の数も求め直す (印は消えるので、遅延を配ったあとの節だけ)。
 template <bool SIZE= true> static void update(int i) {
  const int l= nm[i].ch[0], r= nm[i].ch[1];
  if constexpr(SIZE) nm[i].sz= size(l) + size(r);
  if constexpr(MO) {
   nm[i].sum= M::op(sum(l), sum(r));
   if constexpr(RS) nm[i].rsum= M::op(rsum(r), rsum(l));
  }
 }
 static void propagate(int i, const E& x) {
  Node& t= nm[i];
  if(t.sz & LZ) M::cp(t.laz, x);
  else t.laz= x;
  t.sz|= LZ;
  if constexpr(MO) {
   apply_action<M>(t.sum, x, int(t.sz & SZ));
   if constexpr(RS) apply_action<M>(t.rsum, x, int(t.sz & SZ));
  }
 }
 static void toggle(int i) {
  Node& t= nm[i];
  if constexpr(RS) std::swap(t.sum, t.rsum);
  std::swap(t.ch[0], t.ch[1]), t.sz^= TG;
 }
 // 子 c へ印 f と作用 lz を配る。永続なら c を写してから当てる。
 static void push_child(int& c, unsigned f, const EA& lz) {
  if(c > 0) {
   if constexpr(PERSIST) c= copy_node(c);
   if constexpr(AC)
    if(f & LZ) propagate(c, lz);
   if constexpr(REV)
    if(f & TG) toggle(c);
  } else if constexpr(AC) {
   if(c < 0 && (f & LZ)) {
    if constexpr(PERSIST) c= new_leaf(nl[-c]);
    apply_action<M>(nl[-c], lz, 1);
   }
  }
 }
 // 節 i の印を子へ配る。i の部分木の表す列は変わらないので、永続でも i 自身はその場で書き換えてよい。
 static void push(int i) {
  if constexpr(FL) {
   const unsigned f= nm[i].sz;
   if(!(f >> 30)) return;
   EA lz{};
   if constexpr(AC) lz= nm[i].laz;
   int l= nm[i].ch[0], r= nm[i].ch[1];
   push_child(l, f, lz), push_child(r, f, lz);
   Node& t= nm[i];
   t.ch[0]= l, t.ch[1]= r, t.sz= f & SZ;
  }
 }
 // a が重い側。R が偽なら a の右の背を下りて b をつなぎ、真なら a の左の背を下りて b をつなぐ。t はつなぎ目に使う節。
 template <bool R> static int join_(int t, int a, int b) {
  if constexpr(FL) push(a);
  if constexpr(R) b= join(b, t, nm[a].ch[0]);
  else b= join(nm[a].ch[1], t, b);
  if constexpr(PERSIST) a= copy_node(a);
  if(size(nm[a].ch[R]) * 4 >= msize(b)) return nm[a].ch[!R]= b, update(a), a;
  return nm[a].ch[!R]= nm[b].ch[R], update(a), nm[b].ch[R]= a, update(b), b;
 }
 static int join(int l, int t, int r) {
  const unsigned lsz= size(l), rsz= size(r);
  if(lsz > rsz * 4) return join_<0>(t, l, r);
  if(rsz > lsz * 4) return join_<1>(t, r, l);
  nm[t].ch[0]= l, nm[t].ch[1]= r, update(t);
  return t;
 }
 static int merge(int l, int r) { return !l ? r : !r ? l : join(l, new_node(), r); }
 // 0 < k < size(i) のとき、k の位置で割った左と右と、割れ目にあった節を返す。
 static std::tuple<int, int, int> split_(int i, unsigned k) {
  if constexpr(FL) push(i);
  const int l= nm[i].ch[0], r= nm[i].ch[1];
  const unsigned lsz= size(l);
  if(k == lsz) return {l, i, r};
  if constexpr(PERSIST) i= new_node();
  if(k < lsz) {
   const auto [a, b, c]= split_(l, k);
   return {a, b, join(c, i, r)};
  }
  const auto [a, b, c]= split_(r, k - lsz);
  return {join(l, i, a), b, c};
 }
 static std::pair<int, int> split(int i, unsigned k) {
  if(k == 0) return {0, i};
  if(k >= size(i)) return {i, 0};
  const auto [l, c, r]= split_(i, k);
  release(c);
  return {l, r};
 }
 // i の部分木の列の順の [l, r) の積を、遅延を配らずに求める。fl は祖先から受けた反転の印。
 static T prod_(int i, unsigned l, unsigned r, bool fl) {
  if(i < 0) return nl[-i];
  const unsigned f= nm[i].sz, s= f & SZ;
  if(l == 0 && r == s) return fl ? rsum(i) : sum(i);
  const int a= nm[i].ch[fl], b= nm[i].ch[!fl];
  const bool cf= fl ^ bool(f & TG);
  const unsigned asz= size(a);
  T res;
  if(r <= asz) res= prod_(a, l, r, cf);
  else if(asz <= l) res= prod_(b, l - asz, r - asz, cf);
  else res= M::op(prod_(a, l, asz, cf), prod_(b, 0, r - asz, cf));
  if constexpr(AC)
   if(f & LZ) apply_action<M>(res, nm[i].laz, int(r - l));
  return res;
 }
 // 根から葉まで下り、葉の値に下の節の作用から順に当てる (下の節の作用ほど古い)。
 static T get_(int i, unsigned k) {
  static std::vector<int> ps;
  ps.clear();
  bool fl= false;
  while(i > 0) {
   ps.push_back(i);
   const unsigned f= nm[i].sz;
   const int a= nm[i].ch[fl], b= nm[i].ch[!fl];
   fl^= bool(f & TG);
   const unsigned asz= size(a);
   if(k < asz) i= a;
   else k-= asz, i= b;
  }
  T v= nl[-i];
  if constexpr(AC)
   for(int j= (int)ps.size(); j--;)
    if(nm[ps[j]].sz & LZ) apply_action<M>(v, nm[ps[j]].laz, 1);
  return v;
 }
 static int apply_(int i, unsigned l, unsigned r, const E& x) {
  if(i < 0) {
   if constexpr(PERSIST) i= new_leaf(nl[-i]);
   apply_action<M>(nl[-i], x, 1);
   return i;
  }
  if constexpr(PERSIST) i= copy_node(i);
  if(l == 0 && msize(i) <= r) return propagate(i, x), i;
  push(i);
  int a= nm[i].ch[0], b= nm[i].ch[1];
  const unsigned asz= size(a);
  if(r <= asz) a= apply_(a, l, r, x);
  else if(asz <= l) b= apply_(b, l - asz, r - asz, x);
  else a= apply_(a, l, asz, x), b= apply_(b, 0, r - asz, x);
  nm[i].ch[0]= a, nm[i].ch[1]= b;
  if constexpr(MO) update<false>(i);
  return i;
 }
 // k 番目の葉を f(今の値) にする。道の上の遅延は配ってから下りるので、葉の値は今の値になっている。
 template <class F> static int modify_(int i, unsigned k, const F& f) {
  if(i < 0) {
   const T v= f(nl[-i]);
   if constexpr(PERSIST) return new_leaf(v);
   nl[-i]= v;
   return i;
  }
  push(i);
  if constexpr(PERSIST) i= copy_node(i);
  int a= nm[i].ch[0], b= nm[i].ch[1];
  const unsigned asz= size(a);
  if(k < asz) a= modify_(a, k, f);
  else b= modify_(b, k - asz, f);
  nm[i].ch[0]= a, nm[i].ch[1]= b;
  if constexpr(MO) update<false>(i);
  return i;
 }
 template <class F> static int build(const F& at, int lo, int hi) {
  if(hi - lo == 1) return new_leaf(at(lo));
  const int m= (lo + hi) / 2;
  const int a= build(at, lo, m), b= build(at, m, hi);
  const int i= new_node();
  nm[i].ch[0]= a, nm[i].ch[1]= b, update(i);
  return i;
 }
 // 置き場に n 個の空きを作る。足りなければ倍に伸ばす (ちょうどの大きさで取ると、小さい木を何本も作るたびに作り直すため)。
 template <class V> static void make_room(V& v, std::size_t n) {
  if(v.capacity() < v.size() + n) v.reserve(std::max(v.size() + n, 2 * v.capacity()));
 }
 // n 個の葉と n - 1 個の節を作るので、先に空きを作ってから組む。
 template <class F> static int build(const F& at, int n) {
  if(!n) return 0;
  make_room(nm, n), make_room(nl, n);
  return build(at, 0, n);
 }
 static void dump_(int i, bool fl, std::vector<T>& out, std::vector<E>& acts) {
  if(i < 0) {
   T v= nl[-i];
   if constexpr(AC)
    for(int j= (int)acts.size(); j--;) apply_action<M>(v, acts[j], 1);
   out.push_back(v);
   return;
  }
  const unsigned f= nm[i].sz;
  const int a= nm[i].ch[fl], b= nm[i].ch[!fl];
  const bool cf= fl ^ bool(f & TG);
  if constexpr(AC)
   if(f & LZ) acts.push_back(nm[i].laz);
  dump_(a, cf, out, acts), dump_(b, cf, out, acts);
  if constexpr(AC)
   if(f & LZ) acts.pop_back();
 }
 // 渡した根から届く節に印を付け、置き場の前へ詰める。根の番号は書き換える。
 static void gc_roots(const std::vector<int*>& roots) {
  const std::size_t before= nm.size() + nl.size();
  std::vector<char> mi(nm.size()), ml(nl.size());
  std::vector<int> st;
  for(int* r: roots) st.push_back(*r);
  while(!st.empty()) {
   const int c= st.back();
   st.pop_back();
   if(c > 0) {
    if(mi[c]) continue;
    mi[c]= 1, st.push_back(nm[c].ch[0]), st.push_back(nm[c].ch[1]);
   } else if(c < 0) ml[-c]= 1;
  }
  std::vector<int> ni(nm.size()), nj(nl.size());
  int k= 1, kl= 1;
  for(std::size_t i= 1; i < nm.size(); ++i)
   if(mi[i]) ni[i]= k++;
  for(std::size_t i= 1; i < nl.size(); ++i)
   if(ml[i]) nj[i]= kl++;
  auto remap= [&](int c) { return c > 0 ? ni[c] : c < 0 ? -nj[-c] : 0; };
  for(std::size_t i= 1; i < nm.size(); ++i)
   if(mi[i]) {
    Node n= nm[i];
    n.ch[0]= remap(n.ch[0]), n.ch[1]= remap(n.ch[1]);
    nm[ni[i]]= n;
   }
  for(std::size_t i= 1; i < nl.size(); ++i)
   if(ml[i]) nl[nj[i]]= nl[i];
  nm.resize(k), nl.resize(kl);
  free_nm.clear(), free_nl.clear();
  for(int* r: roots) *r= remap(*r);
  const std::size_t live= nm.size() + nl.size();
  gc_at= std::max<std::size_t>(std::size_t(1) << 22, (2 * live > before ? 4 : 2) * live);
 }
 int root= 0;
 static WeightBalancedTree of(int rt) {
  WeightBalancedTree s;
  s.root= rt;
  return s;
 }
public:
 WeightBalancedTree()= default;
 explicit WeightBalancedTree(int n, const T& v= T()) { root= build([&](int) { return v; }, n); }
 WeightBalancedTree(const std::vector<T>& v) { root= build([&](int i) { return v[i]; }, (int)v.size()); }
 template <class It, std::enable_if_t<!std::is_integral_v<It>, int> = 0> WeightBalancedTree(It bg, It ed) {
  const std::vector<T> v(bg, ed);
  root= build([&](int i) { return v[i]; }, (int)v.size());
 }
 // 置き場を節と葉それぞれ n 個ぶん先に取る (配列を作り直して写す分を省く)。
 static void reserve(std::size_t n) { nm.reserve(n), nl.reserve(n); }
 int size() const { return root ? (int)size(root) : 0; }
 bool empty() const { return !root; }
 void clear() { root= 0; }
 std::pair<WeightBalancedTree, WeightBalancedTree> split(int k) const {
  const auto [l, r]= split(root, k);
  return {of(l), of(r)};
 }
 std::tuple<WeightBalancedTree, WeightBalancedTree, WeightBalancedTree> split3(int a, int b) const {
  const auto [tmp, r]= split(root, b);
  const auto [l, c]= split(tmp, a);
  return {of(l), of(c), of(r)};
 }
 WeightBalancedTree& operator+=(const WeightBalancedTree& rhs) { return root= merge(root, rhs.root), *this; }
 WeightBalancedTree operator+(const WeightBalancedTree& rhs) const { return of(merge(root, rhs.root)); }
 void insert(int k, const T& v) {
  const auto [l, r]= split(root, k);
  root= merge(merge(l, new_leaf(v)), r);
 }
 void push_back(const T& v) { root= merge(root, new_leaf(v)); }
 void push_front(const T& v) { root= merge(new_leaf(v), root); }
 T erase(int k) {
  const auto [l, tmp]= split(root, k);
  const auto [t, r]= split(tmp, 1);
  const T v= nl[-t];
  release(t);
  root= merge(l, r);
  return v;
 }
 T pop_back() { return erase(size() - 1); }
 T pop_front() { return erase(0); }
 T get(int k) const { return get_(root, k); }
 T operator[](int k) const { return get_(root, k); }
 void set(int k, const T& v) {
  root= modify_(root, k, [&](const T&) { return v; });
 }
 // k 番目を op(今の値, v) にする。
 void mul(int k, const T& v) {
  static_assert(MO, "mul はモノイドがあるときだけ");
  root= modify_(root, k, [&](const T& x) { return M::op(x, v); });
 }
 T prod(int l, int r) const {
  static_assert(MO, "prod はモノイドがあるときだけ");
  if(l >= r) return M::ti();
  return prod_(root, l, r, false);
 }
 T all_prod() const {
  static_assert(MO, "all_prod はモノイドがあるときだけ");
  return root ? sum(root) : M::ti();
 }
 void apply(int l, int r, const E& x) {
  static_assert(AC, "apply は作用があるときだけ");
  if(l < r) root= apply_(root, l, r, x);
 }
 void reverse() {
  static_assert(REV, "reverse は REV のときだけ");
  if(root > 0) {
   if constexpr(PERSIST) root= copy_node(root);
   toggle(root);
  }
 }
 void reverse(int a, int b) {
  static_assert(REV, "reverse は REV のときだけ");
  if(b - a < 2) return;
  const auto [tmp, r]= split(root, b);
  auto [l, c]= split(tmp, a);
  if constexpr(PERSIST) c= copy_node(c);
  toggle(c);
  root= merge(merge(l, c), r);
 }
 std::vector<T> dump() const {
  std::vector<T> out;
  std::vector<E> acts;
  out.reserve(size());
  if(root) dump_(root, false, out, acts);
  return out;
 }
 // 永続のとき、置き場が前の gc のあとに生きていた節の 2 倍 (半分より多くが生き残ったときは 4 倍、少なくとも 2^22 個) まで
 // 伸びたら真。
 static bool pool_empty() { return PERSIST && nm.size() + nl.size() >= gc_at; }
 // 渡した版から届く節だけを残して置き場を詰める。渡さなかった木は使えなくなる。
 static void gc(std::vector<WeightBalancedTree>& vs) {
  std::vector<int*> rs;
  rs.reserve(vs.size());
  for(auto& v: vs) rs.push_back(&v.root);
  gc_roots(rs);
 }
 template <class... Ps> static void gc(WeightBalancedTree& v, Ps&... vs) {
  std::vector<int*> rs{&v.root, &vs.root...};
  gc_roots(rs);
 }
};


struct Solver {
  using M = monoid::PolyHash61;
  using T = M::T;
  using P = WeightBalancedTree<M, false, true>;
  P s;
  int m;
  static bool less(const T &x, const T &y) { return x.h < y.h; }
  explicit Solver(const std::string &t, int mm) : m(mm) {
    // 置き場が 4M 節ほどに伸びると gc が走るので、そこで配列を作り直さないよう先に取る。
    P::reserve((std::size_t(1) << 22) + (std::size_t(1) << 16));
    std::vector<T> v(t.size());
    for(size_t i = 0; i < t.size(); ++i) v[i] = M::from_char(t[i]);
    s = P(v.begin(), v.end());
  }
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    if(s.size() > m) s = s.split(m).first;
    if(P::pool_empty()) P::gc(s);
  }
  // s[a, b) と s[c, d) の最長共通接頭辞。長さを倍にして範囲を絞ってから二分探索する。
  int lcp(int a, int b, int c, int d) const {
    const int lim = std::min(b - a, d - c);
    if(lim <= 0) return 0;
    auto eq = [&](int k) { return s.prod(a, a + k) == s.prod(c, c + k); };
    if(eq(lim)) return lim;
    int ok = 0, ng = lim + 1;
    for(int k = 1; k <= lim; k *= 2) {
      if(!eq(k)) {
        ng = k;
        break;
      }
      ok = k;
    }
    while(ng - ok > 1) {
      const int mid = (ok + ng) / 2;
      (eq(mid) ? ok : ng) = mid;
    }
    return ok;
  }
  int compare(int a, int b, int c, int d) const {
    const int n1 = b - a, n2 = d - c, w = std::min(n1, n2);
    const int k = lcp(a, b, c, d);
    if(k == w) return (n1 > n2) - (n1 < n2);
    return less(s.get(a + k), s.get(c + k)) ? -1 : 1;
  }
};
