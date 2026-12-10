// 期待出力を作る参照実装。submissions/lib-neo-hld.hpp を pj の閉包の展開で 1 ファイルに固定したもの。
// Library を直しても期待出力は変わらない。
#include <algorithm>
#include <array>
#include <map>
#include <utility>
#include <vector>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
#include <cstddef>
#include <ranges>
#include <tuple>
#include <type_traits>
// 辺の並びを受ける口の判定 (EdgeRange)。辺の型は決め打ちせず、要素を構造化束縛で 2 つの端点に分けられる並びなら何でも
// アルゴリズムに渡せる (vector<Edge>、vector<array<int, 2>>、vector<pair<int, int>>、メンバが 2 つの自前の struct の並び)。
// アルゴリズムはこのヘッダだけを include する。辺の型 (Edge) と入力を読むときの入れ物 (EdgeList) は EdgeList.hpp にあり、
// こちらには無いので、同じ提出にグローバルな Edge を持つライブラリを混ぜても名前がぶつからない。
//   edge_value: 要素を構造化束縛で 2 つの端点に分けられる型か。
//   EdgeRange:  番号で引ける範囲で、要素が edge_value の型の並び。int の列 (親の列など) を辺の並びと取り違えない。
namespace edge_range_internal {
// タプルの口 (std::pair、std::array、std::tuple) を持つ型の要素数。持たない型は 0。
template <class T, class= void> struct tuple_arity: std::integral_constant<std::size_t, 0> {};
template <class T> struct tuple_arity<T, std::void_t<decltype(std::tuple_size<T>::value)>>: std::integral_constant<std::size_t, std::tuple_size<T>::value> {};
// 要素を構造化束縛で 2 つの端点に分けられる型か。集約でメンバが 2 つの型 (Edge など。int 2 つで初期化できて、
// int 3 つでは初期化できない) と、要素数が 2 のタプルの口を持つ型を受ける。int や vector はどちらでもない。
template <class T> concept edge_value= (std::is_aggregate_v<T> && requires { T{int(), int()}; } && !requires { T{int(), int(), int()}; }) || tuple_arity<T>::value == 2;
}  // namespace edge_range_internal
template <class R> concept EdgeRange= std::ranges::random_access_range<R> && std::ranges::sized_range<R> && edge_range_internal::edge_value<std::ranges::range_value_t<R>>;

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

// 無向グラフの二辺連結成分分解。comp[v] は頂点 v の成分の番号 (0 以上 count 未満)。自己ループと多重辺があってもよい。
// DFS の前に次数 1 以下の頂点を待ち行列で剥がす。剥がした頂点の辺は橋なので、剥がした頂点はどれも 1 頂点の成分。頂点ごとに次数と
// 残っている隣接の番号の XOR を 1 つの配列に並べて持ち、次数が 1 になった頂点の残りの隣接は XOR の値そのものなので、隣接を組まずに
// 辺の列だけで剥がせる。積むかどうかは分岐にせず、待ち行列の先の頂点を先読みする。剥がしたあとの 2-core の頂点に 0 から番号を
// 振り直し、2-core の CSR を組む (端が剥がれた辺と自己ループは、辺の番号で回す 8 つの番兵に書いて捨てる)。DFS は頂点ごとの記録
// {CSR の始まり, 終わり, 最初の隣接, 2 番目の隣接} で回す path-based (Gabow) で、親への木の辺は 1 本だけ飛ばし (平行な辺は後ろ向きの
// 辺)、次数 2 の頂点では親でない方の隣接 n0 ^ n1 ^ 親 だけを見る。成分の番号は、2-core の成分を DFS で閉じた順に振り、そのあとに
// 剥がした頂点を頂点の番号の順に振る。作業領域は 2 MB 以上なら、Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む。
// procon-judge の yosupo-two-edge-connected-components で書き比べた gabow_crec_aos_d8pf_hp を写したもの。
struct TwoEdgeConnectedComponents {
 int count;              // 成分の数
 std::vector<int> comp;  // 頂点ごとの成分の番号 (0 以上 count 未満)
};
namespace two_edge_connected_components_internal {
using u32= unsigned;
constexpr u32 NIL= ~u32(0);
}
template <EdgeRange Es>
inline TwoEdgeConnectedComponents two_edge_connected_components(int n, const Es& edges) {
 using namespace two_edge_connected_components_internal;
 struct R {
  u32 s, e, n0, n1;
 };
 struct F {
  u32 v, i, e, par, pv;
 };
 const u32 N= n;
 const std::size_t m= edges.size();
 auto W= [](std::size_t x) { return (x + 15) & ~std::size_t(15); };
 alloc_internal::RawRegion<unsigned> buf(W(2 * std::size_t(N + 1)) + 5 * W(N + 1) + W(N + 10) + W(2 * m + 2) + W(5 * std::size_t(N)) + W(4 * std::size_t(N)));
 u32* cur= buf.get();
 auto take= [&](std::size_t x) {
  u32* r= cur;
  cur+= W(x);
  return r;
 };
 // dg[2 v] が次数、dg[2 v + 1] が残っている隣接の XOR。id は頂点から 2-core の番号 (剥がした頂点は NIL)、q は剥がしの待ち行列で、
 // 使い終わったら 2-core の番号から頂点への表にする。off は番兵 8 つの分だけ多めに取る。鍵は DFS のスタックに載っている間はその位置
 // (1 から)、成分に入ったら NIL - (成分の番号)。
 u32 *dg= take(2 * std::size_t(N + 1)), *id= take(N + 1), *q= take(N + 1), *off= take(N + 10), *adj= take(2 * m + 2);
 u32 *st= take(N + 1), *bs= take(N + 1), *key= take(N + 1);
 F* fs= reinterpret_cast<F*>(take(5 * std::size_t(N)));
 R* rec= reinterpret_cast<R*>(take(4 * std::size_t(N)));
 auto D= [&](u32 v) -> u32& { return dg[2 * v]; };
 auto X= [&](u32 v) -> u32& { return dg[2 * v + 1]; };
 std::memset(dg, 0, 2 * std::size_t(N) * sizeof(u32));
 // 次数と XOR。自己ループは足す値を 0 にして分岐なしで捨てる。16 本先の辺の端を先読みする。
 for(std::size_t i= 0; i < m; ++i) {
  const auto& [f0, f1]= edges[std::min(i + 16, m - 1)];
  __builtin_prefetch(&D(f0)), __builtin_prefetch(&D(f1));
  const auto& [a0, b0]= edges[i];
  const u32 a= a0, b= b0, d= a != b;
  D(a)+= d, D(b)+= d, X(a)^= b & -d, X(b)^= a & -d;
 }
 // 次数 1 の頂点を剥がす。積むかどうかは分岐にせず、毎回 q の末尾に書いて、次数がちょうど 1 になったときだけ末尾を進める。
 // 出した頂点の次数が 0 なら XOR も 0 で、隣接は頂点 0 になり、0 を足し引きするだけで済む。16 個先と 8 個先の頂点を先読みする。
 u32 qt= 0;
 for(u32 v= 0; v < N; ++v) q[qt]= v, qt+= D(v) == 1;
 for(u32 qh= 0; qh < qt; ++qh) {
  const u32 a= q[std::min(qh + 16, qt - 1)];
  __builtin_prefetch(&D(a));
  const u32 ub= X(q[std::min(qh + 8, qt - 1)]);
  __builtin_prefetch(&D(ub));
  const u32 v= q[qh], live= D(v), u= X(v);
  D(v)= 0, X(u)^= v & -live;
  const u32 du= D(u) - live;
  D(u)= du, q[qt]= u, qt+= live & (du == 1);
 }
 // 2-core の頂点に番号を振り、CSR を組む。off[x] は x までの次数の累積で、辺を置くたびに減らして始まりにする。端が剥がれた辺と
 // 自己ループは、番兵 n2 + 1 から n2 + 8 に辺の番号で回して書き、番兵の位置は減らさない (同じ番地の読み書きが辺ごとに直列に
 // つながらない)。番兵の書く位置は 2-core の辺の終わりで、off[n2] もそこを指す。16 本先の辺の端の番号と 8 本先の辺の端の off を
 // 先読みする。
 u32* orig= q;
 u32 s= 0, n2= 0;
 for(u32 v= 0; v < N; ++v) {
  const u32 d= D(v), c= -u32(d >= 2);
  id[v]= n2 | ~c, orig[n2]= v, s+= d, off[n2]= s, n2-= c;
 }
 for(u32 j= 0; j <= 8; ++j) off[n2 + j]= s;
 for(std::size_t i= 0; i < m; ++i) {
  const auto& [f0, f1]= edges[std::min(i + 16, m - 1)];
  __builtin_prefetch(id + f0), __builtin_prefetch(id + f1);
  const auto& [g0, g1]= edges[std::min(i + 8, m - 1)];
  __builtin_prefetch(off + std::min(id[g0], n2)), __builtin_prefetch(off + std::min(id[g1], n2));
  const auto& [a0, b0]= edges[i];
  const u32 ia= id[a0], ib= id[b0], sk= -u32((ia == NIL) | (ib == NIL) | (ia == ib)), dm= n2 + 1 + (u32(i) & 7);
  const u32 a= (ia & ~sk) | (dm & sk), b= (ib & ~sk) | (dm & sk), l= 1 + sk;
  const u32 pa= off[a] - l;
  adj[pa]= b, off[a]= pa;
  const u32 pb= off[b] - l;
  adj[pb]= a, off[b]= pb;
 }
 std::memset(key, 0, (n2 + 1) * sizeof(u32));
 for(u32 x= 0; x < n2; ++x) {
  const u32 b= off[x], e= off[x + 1];
  rec[x]= {b, e, adj[b], adj[b + 1]};  // 2-core の頂点の次数は 2 以上
 }
 // path-based。bs は成分の根の候補の位置のスタック。いまの頂点の隣接の位置 i が s0 なら n0、s0 + 1 なら n1、それ以外は adj[i]。
 // 子から帰ったら s0 を NIL - 1 にして adj から読む。pv はいまの頂点のスタックでの位置。無向グラフの DFS には横向きの辺が無く、
 // 成分に入った頂点への辺は子孫への辺なので、成分に入った頂点の鍵をどの位置より大きい値にしておけば、何も捨てない。
 u32 top= 0, bt= 0, nc= 0;
 for(u32 r= 0; r < n2; ++r) {
  if(key[r]) continue;
  const R c= rec[r];
  u32 v= r, i= c.s, e= c.e, s0= c.s, n0= c.n0, n1= c.n1, par= NIL;
  st[top++]= v, key[v]= top, bs[bt++]= top;
  u32 pv= top;
  F* sp= fs;
  for(;;) {
   if(i != e) {
    const u32 w= i == s0 ? n0 : i == s0 + 1 ? n1 : adj[i];
    ++i;
    if(w == par) {
     par= NIL;
     continue;
    }
    const u32 kw= key[w];
    if(!kw) {
     *sp++= {v, i, e, par, pv};
     const R cw= rec[w];
     par= v, v= w, i= s0= cw.s, e= cw.e, n0= cw.n0, n1= cw.n1;
     const u32 m2= -u32(e - i == 2);
     n0^= (n1 ^ par) & m2, e-= m2 & 1, par|= m2;
     st[top++]= v, key[v]= pv= top, bs[bt++]= top;
    } else
     while(kw < bs[bt - 1]) --bt;
   } else {
    if(pv == bs[bt - 1]) {
     --bt;
     const u32 k= NIL - nc++;
     while(top >= pv) key[st[--top]]= k;
    }
    if(sp == fs) break;
    --sp, v= sp->v, i= sp->i, e= sp->e, par= sp->par, pv= sp->pv, s0= NIL - 1;
   }
  }
 }
 // 剥がした頂点は、2-core の成分のあとに頂点の番号の順に番号を振る。key[n2] は 0 なので、剥がした頂点 (id = NIL) で引いてもよい。
 TwoEdgeConnectedComponents res{0, std::vector<int>(N)};
 u32 k= nc;
 for(u32 v= 0; v < N; ++v) {
  const u32 x= id[v], p= -u32(x == NIL);
  res.comp[v]= int(((NIL - key[std::min(x, n2)]) & ~p) | (k & p)), k-= p;
 }
 res.count= int(k);
 return res;
}

// 和のモノイド monoid::Sum<T>。可換 (commute)。
// 速い木は neo/base/ds/range/segtree/Sum.hpp にあり、このヘッダは読まない。
namespace monoid {
template <class V> struct Sum {
 using T= V;
 using commute= void;
 static constexpr T ti() { return T(); }
 static constexpr T op(T a, T b) { return a + b; }
};
}

#include <algorithm>
#include <bit>
#include <cassert>
#include <type_traits>
#include <vector>
// 区間代入と区間の積のモノイド monoid::AssignProd<M>。M は SegmentTree と同じモノイド (T、ti、op) で、
// 可換でなくてよい。作用は T の値の代入。
// 速い木は neo/base/ds/range/segtree/AssignProd.hpp にあり、このヘッダは読まない。
namespace monoid {
template <class M> struct AssignProd {
 using T= typename M::T;
 using E= T;
 static T ti() { return M::ti(); }
 static T op(const T& a, const T& b) { return M::op(a, b); }
 // 汎用の形で使うときの作用 (x を len 個並べた積を二分累乗で)。SegmentTree はこの構造体を受けると下の形に替わる。
 static void mp(T& v, const E& x, int len) {
  T r= M::ti(), b= x;
  for(; len; len>>= 1, b= M::op(b, b))
   if(len & 1) r= M::op(r, b);
  v= r;
 }
 static void cp(E& pre, const E& suf) { pre= suf; }
};
}

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>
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

#include <cassert>
#include <cstddef>
#include <type_traits>
#include <vector>
// 可換な群の M を受ける、8 個ずつの接頭辞積の木 (WideGroupTree)。SegmentTree<M> の主のテンプレートは、M が
// inv と commute を名乗り、作用を持たず、M::T が浮動小数点の型でないとき、この木を土台にする。
// 段 h の表の f 番目には、f と同じ塊 (8 個ずつ) の中で f より前にある子の積を持ち、[0, r) の積は段ごとに表の
// (r >> 3h) 番目を 1 つずつ掛けて足す。1 点の積み込みは、段ごとに塊の後ろ側の接頭辞へ x を掛ける。
// 値は M::T のまま持ち、積は M::op、差は M::inv で出す。和の Wide (segtree/Sum.hpp) は u64 の桁あふれのまま
// 足して差で戻すが、こちらは値そのものを持つので、途中の積が T の範囲を超える入力では M::op のあふれのままになる
// (符号付きの足し算なら未定義。T の範囲に収まる答えが出るのは、途中の積も T に収まるときだけ)。
// 浮動小数点の型を外すのは、接頭辞の差を取ると桁が落ちるため (monoid::Additive<PlusTimes<double>> も inv と
// commute を持つ)。可換でない群は、1 点の積み込みで塊の中の後ろの接頭辞に x を掛けられないので、二分木のまま。
namespace segtree_group_internal {
constexpr int LB= 3, B= 1 << LB;
// 8 分の接頭辞積の木で受ける M の条件。振り分け (SegmentTree.hpp の主のテンプレート) と Wide の static_assert が
// この 1 つを見る。
template <class M> inline constexpr bool use_wide_group= Group<M> && Commutative<M> && !Action<M> && !FloatingValue<M>;
template <class M> class Wide {
 using T= typename M::T;
 int n= 0, H= 0;
 std::size_t loff[24]= {};  // 段 h の表は mem の loff[h] から (写しても壊れないよう、ポインタでなくずれで持つ)
 std::vector<T, alloc_internal::AllocNoInit<T>> mem;
 template <class F> void build(const F& init) {
  const std::size_t N= n;
  H= 1;
  while((N >> (H * LB)) != 0) ++H;
  std::size_t total= 0;
  for(int h= 0; h < H; ++h) loff[h]= total, total+= ((N >> ((h + 1) * LB)) + 1) << LB;
  mem.resize(total);
  T* lv[24];
  for(int h= 0; h < H; ++h) lv[h]= mem.data() + loff[h];
  // 段 0 は塊の中の左からの積で、init から直接書く。段 h + 1 の子の値は段 h の塊の積で、cur に残して下から順に作る。
  const std::size_t m0= ((N >> LB) + 1) << LB, full= N & ~std::size_t(B - 1);
  std::vector<T> cur(m0 >> LB), nxt;
  for(std::size_t f= 0; f < full; f+= B) {
   T s= M::ti();
   for(int j= 0; j < B; ++j) {
    lv[0][f + j]= s;
    s= M::op(s, init(int(f + j)));
   }
   cur[f >> LB]= s;
  }
  for(std::size_t f= full; f < m0; f+= B) {
   T s= M::ti();
   for(int j= 0; j < B; ++j) {
    lv[0][f + j]= s;
    if(f + j < N) s= M::op(s, init(int(f + j)));
   }
   cur[f >> LB]= s;
  }
  for(int h= 1; h < H; ++h) {
   const std::size_t m= ((N >> ((h + 1) * LB)) + 1) << LB;
   nxt.assign(m >> LB, M::ti());
   for(std::size_t f= 0; f < m; ++f) {
    const std::size_t j= f & (B - 1);
    if(j != 0) lv[h][f]= M::op(lv[h][f - 1], f - 1 < cur.size() ? cur[f - 1] : M::ti());
    else lv[h][f]= M::ti();
    if(j == B - 1) nxt[f >> LB]= M::op(lv[h][f], f < cur.size() ? cur[f] : M::ti());
   }
   cur.swap(nxt);
  }
 }
 const T* L(int h) const { return mem.data() + loff[h]; }
 T* L(int h) { return mem.data() + loff[h]; }
 [[gnu::always_inline]] T prefix(int r) const {
  T s= M::ti();
  for(int h= 0; h < H; ++h) s= M::op(s, L(h)[std::size_t(r) >> (h * LB)]);
  return s;
 }
public:
 Wide()= default;
 explicit Wide(int n): n(n) {
  build([](int) { return M::ti(); });
 }
 Wide(int n, T x): n(n) {
  build([&](int) { return x; });
 }
 Wide(const std::vector<T>& v): n(v.size()) {
  build([&](int i) { return v[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<T, const F&, int>, int> = 0> Wide(int n, const F& init): n(n) { build(init); }
 int size() const { return n; }
 T get(int i) const { return prod(i, i + 1); }
 T operator[](int i) const { return get(i); }
 [[gnu::always_inline]] void set(int i, T x) { mul(i, M::op(M::inv(get(i)), x)); }
 // a[i] = a[i] * x (この木では積み込み)。塊の中で後ろの接頭辞へ x を掛ける。選択を op の第 2 引数の側に置く
 // (前のレーンは ti を掛けるだけで値が変わらない) と、x86_64 の gcc 15 では vpand/vpandn と vpaddq の
 // 4 レーン 2 組、arm の clang では add.2d の 2 レーンになり、どちらも分岐が消える。塊の 8 個を条件つきで
 // 回す形は x86_64 で vpmaskmovq と分岐になった (arm ではベクトル化されなかった)。AVX2 の intrinsics は書かない。
 [[gnu::always_inline]] void mul(int p, T x) {
  for(int h= 0; h < H; ++h) {
   const std::size_t c= std::size_t(p) >> (h * LB);
   T* blk= L(h) + ((c >> LB) << LB);
   const int j0= int(c & (B - 1));
   for(int j= 0; j < B; ++j) blk[j]= M::op(blk[j], j > j0 ? x : M::ti());
  }
 }
 // [l, r) の積。2 つの接頭辞を同じループで読む。
 [[gnu::always_inline]] T prod(int l, int r) const {
  T pl= M::ti(), pr= M::ti();
  for(int h= 0; h < H; ++h) {
   const std::size_t sh= h * LB;
   pl= M::op(pl, L(h)[std::size_t(l) >> sh]);
   pr= M::op(pr, L(h)[std::size_t(r) >> sh]);
  }
  return M::op(M::inv(pl), pr);
 }
 T all_prod() const { return prefix(n); }
 // check(prod(l, r)) が真になる最大の r。境目 x の真偽 g(x) を「x <= l なら真、x > n なら偽、ほかは
 // check(prod(l, x))」とすると、真の並びのあとに偽の並びが来るので、各段で塊の中の最後の真の子へ下りる。
 template <class C> int max_right(int l, const C& check) const {
  assert(0 <= l && l <= n && check(M::ti()));
  const T base= prefix(l);
  T acc= M::ti();
  std::size_t b= 0;
  for(int h= H - 1;; --h) {
   const int sh= h * LB;
   const std::size_t start= b << (sh + LB);
   int jb= 0;
   for(int j= 1; j < B; ++j) {
    const std::size_t x= start + (std::size_t(j) << sh);
    if(x > std::size_t(n)) break;
    if(x > std::size_t(l) && !check(M::op(M::inv(base), M::op(acc, L(h)[(b << LB) + j])))) break;
    jb= j;
   }
   if(h == 0) return int(start + jb);
   acc= M::op(acc, L(h)[(b << LB) + jb]);
   b= (b << LB) + jb;
  }
 }
 // check(prod(l, r)) が真になる最小の l。g(x) を「x >= r なら真、ほかは check(prod(x, r))」とすると、
 // 偽の並びのあとに真の並びが来るので、各段で塊の中の最後の偽の子へ下りる。
 template <class C> int min_left(int r, const C& check) const {
  assert(0 <= r && r <= n && check(M::ti()));
  const T top= prefix(r);
  if(check(top)) return 0;
  T acc= M::ti();
  std::size_t b= 0;
  for(int h= H - 1;; --h) {
   const int sh= h * LB;
   const std::size_t start= b << (sh + LB);
   int jf= 0;  // 塊の始まり (j = 0) はいつも偽
   for(int j= B - 1; j >= 1; --j) {
    const std::size_t x= start + (std::size_t(j) << sh);
    if(x >= std::size_t(r)) continue;
    if(check(M::op(M::inv(M::op(acc, L(h)[(b << LB) + j])), top))) continue;
    jf= j;
    break;
   }
   if(h == 0) return int(start + jf + 1);
   acc= M::op(acc, L(h)[(b << LB) + jf]);
   b= (b << LB) + jf;
  }
 }
 static_assert(use_wide_group<M>, "WideGroupTree は inv と commute を持つ可換な群で、作用を持たず、M::T が浮動小数点の型でない M だけを受けます。ほかの M は SegmentTree<M> (作用が無ければ二分木になる) か BinarySegmentTree を使ってください");
};
}  // namespace segtree_group_internal
// 実装の名前。SegmentTree<M> が可換な群を 8 分の接頭辞積の木で受けたときの中身。
template <class M> using WideGroupTree= segtree_group_internal::Wide<M>;

// セグメント木。構造体 M でモノイドと作用を渡す (今の Library の SegmentTree と同じ決まり)。
//   モノイド: using T、static T ti() (単位元)、static T op(T a, T b)
//   作用:     using E、static void mp(T& v, E x) か mp(T& v, E x, int len) (len は区間の長さ)、
//             static void cp(E& pre, E suf) (pre を先に、suf をあとに当てる合成を pre に書く)
//   mp が bool を返す形は Beats で、偽なら子へ下りて作り直す (葉では必ず真を返すこと)。
// モノイドだけなら点の更新と区間の積、両方あれば遅延セグ木、作用だけなら双対セグ木になる。
// neo/base/ds/range/segtree/ の標準の構造体 (monoid::Sum など) を渡すと、そのヘッダが中身を速い形に替える。
// ここにあるのは、それ以外の構造体を受ける二分木の汎用の形 (inv と commute を持つ可換な群は segtree/Group.hpp の 8 分の接頭辞積の木になる)。大きさは 2 の冪に揃え、ACL と同じ非再帰で書く。
// 区間の積は、値が算術型なら節が決まった段ですぐ畳み、それ以外は覆う節の番号を分岐なしで集めてから左と右の 2 本の
// 鎖で畳む。作用が残っているかは別の配列の印で持つので、作用の型に恒等元は要らない。
namespace segment_tree_internal {
// モノイドと作用の判定は neo/base/core/algebra/concepts.hpp (Monoid、Action)。作用の型は ActionOf から取る。
// どちらでもよい構造は、1 つの concept にしてから見る (足りないメンバをコンパイラが両方の理由で出す)。
template <class M> concept monoid_or_action= Monoid<M> || Action<M>;
// 確保は neo/base/core/util/alloc.hpp の Alloc を使う。永続のセグメント木などが古い名前で書いているので、別名を残す。
template <class T, std::size_t OFF= 0> using Alloc= alloc_internal::Alloc<T, OFF>;
template <class T> using Vec= std::vector<T, Alloc<T>>;
// 同じ添字で引く 2 本目の配列 (遅延の lz と印) は、先頭を 2 KB と 64 byte ずらす。どちらも 2 MB 境界から始めると、要素が
// 同じ大きさなら d[k] と lz[k] の番地の下位 21 bit がいつもそろい、Xeon 6975P-C で 2 割遅かった
// (procon-judge の self-segtree-range-assign-range-sum、ずらすと 132 ms が 108 ms)。
inline constexpr std::size_t STAGGER= 2048 + 64;
template <class T> using VecS= std::vector<T, alloc_internal::Alloc<T, STAGGER>>;
// 作用が残っているかの印。unsigned char の配列だと、印を書くたびに gcc がほかのメンバと重なりうるとみなして、配列の
// 先頭や大きさを読み直す (char の型はどの型とも重なりうる決まり)。bool を下に持つ enum なら重ならない。
enum class Flag: bool { off, on };
template <class M> class Generic {
 using T= typename M::T;
 using E= typename ActionOf<M>::type;
 // 小さい作用は値で渡す。参照で渡すと、子の lz への書き込みと重なりうるとみなされて、書くたびに読み直しが入る。
 using Ea= std::conditional_t<std::is_trivially_copyable_v<E> && sizeof(E) <= 32, E, const E&>;
 static constexpr bool MO= Monoid<M>, AC= Action<M>;
 static_assert(monoid_or_action<M>, "M にはモノイド (T, ti, op) か作用 (T, E, mp, cp) が要る");
 int n= 0, lg= 0, sz= 1;
 Vec<T> d;  // モノイドがあれば節 1..2sz-1 の値、作用だけなら葉の値 (sz 個)
 VecS<E> lz;
 VecS<Flag> fl;
 // 作用の当て方は neo/base/core/algebra/concepts.hpp の apply_action (mp の 4 つの形) にそろえる。
 // 子の添字は 2k と 2k | 1 と書く。2k + 1 と書くと gcc が 2 つの子を 16 byte の 1 回の読み込みにまとめ、直前の段で
 // 8 byte で書いた子から値を受け取れずに、書き込みが終わるまで段ごとに待つ (procon-judge の self-segtree-point-set-range-min)。
 void update(int k) { d[k]= M::op(d[k << 1], d[k << 1 | 1]); }
 // 節 k (長さ len) に作用 x を当てる。印は分岐の外で書く。印で分けて書くと、子の印の有無で決まる予測しにくい分岐が
 // 子ごとに残る。cp が代入 (pre = suf) なら、両方の枝が lz[k] = x になって分岐が消える。
 void all_apply(int k, Ea x, int len) {
  if(k < sz) {
   if(fl[k] == Flag::on) M::cp(lz[k], x);
   else lz[k]= x;
   fl[k]= Flag::on;
  }
  if constexpr(MO) {
   if(!apply_action<M>(d[k], x, len)) push(k, len), update(k);
  } else if(k >= sz) apply_action<M>(d[k - sz], x, 1);
 }
 void push(int k, int len) {
  if(fl[k] == Flag::on) {
   Ea x= lz[k];
   all_apply(k << 1, x, len >> 1), all_apply(k << 1 | 1, x, len >> 1), fl[k]= Flag::off;
  }
 }
 // 葉 l と r - 1 (どちらも sz を足した番号) の祖先のうち、区間の途中で切れるものを根から配る。
 [[gnu::always_inline]] void push_ends(int l, int r) {
  for(int i= lg; i >= 1; --i) {
   if(((l >> i) << i) != l) push(l >> i, 1 << i);
   if(((r >> i) << i) != r) push((r - 1) >> i, 1 << i);
  }
 }
 void push_path(int p) {
  for(int i= lg; i >= 1; --i) push(p >> i, 1 << i);
 }
 template <class F> void build(const F& init) {
  sz= std::bit_ceil(unsigned(std::max(n, 1))), lg= std::countr_zero(unsigned(sz));
  if constexpr(MO) {
   d.assign(2 * sz, M::ti());
   for(int i= 0; i < n; ++i) d[sz + i]= init(i);
   for(int k= sz - 1; k >= 1; --k) update(k);
  } else {
   d.assign(sz, T());
   for(int i= 0; i < n; ++i) d[i]= init(i);
  }
  if constexpr(AC) lz.assign(sz, E()), fl.assign(sz, Flag::off);
 }
public:
 Generic()= default;
 explicit Generic(int n): n(n) {
  if constexpr(MO) build([](int) { return M::ti(); });
  else build([](int) { return T(); });
 }
 Generic(int n, T x): n(n) {
  build([&](int) { return x; });
 }
 Generic(const std::vector<T>& a): n(a.size()) {
  build([&](int i) { return a[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<T, const F&, int>, int> = 0> Generic(int n, const F& init): n(n) { build(init); }
 int size() const { return n; }
 T get(int i) {
  if constexpr(AC) {
   // 根から葉への道では上の節ほど新しい作用なので、葉の値に下の節から順に当てる (書き込みなし)。
   T v= MO ? d[sz + i] : d[i];
   for(int k= (sz + i) >> 1; k >= 1; k>>= 1)
    if(fl[k] == Flag::on) apply_action<M>(v, lz[k], 1);
   return v;
  } else return d[sz + i];
 }
 T operator[](int i) { return get(i); }
 void set(int i, T x) {
  const int p= sz + i;
  if constexpr(AC) push_path(p);
  if constexpr(MO) {
   d[p]= x;
   for(int k= p >> 1; k >= 1; k>>= 1) update(k);
  } else d[i]= x;
 }
 void mul(int i, T x) {
  static_assert(MO, "mul はモノイドがあるときだけ");
  set(i, M::op(get(i), x));
 }
 // 葉に値を書くだけで、根までの節を作り直さない (今の Library の unsafe_set と同じ)。葉を書き終えたら build() で
 // 上を一度に作る。作用 (遅延) は押し下ろさず、葉の値にも当てないので、作用つきの木では make の直後だけ使う。
 [[gnu::always_inline]] void unsafe_set(int i, T x) {
  static_assert(MO, "unsafe_set はモノイドがあるときだけ");
  d[sz + i]= x;
 }
 // 葉に unsafe_set で書いた値を、上へ一度に畳む (今の Library の引数なしの build と同じ)。O(sz)。
 void build() {
  static_assert(MO, "build はモノイドがあるときだけ");
  for(int k= sz - 1; k >= 1; --k) update(k);
 }
 T prod(int l, int r) {
  static_assert(MO, "prod はモノイドがあるときだけ");
  l+= sz, r+= sz;
  if constexpr(AC) push_ends(l, r);
  if constexpr(std::is_arithmetic_v<T>) {
   // 値が算術型なら演算は軽いとみなし、節が決まった段ですぐ値を読む 1 本のループにする。分岐なしで集めてから
   // 読む形は、値の読み込みが集め終わるまで始まらず、x64 の最小で今の Library より遅かった (procon-judge の
   // self-segtree-point-set-range-min)。
   T sl= M::ti(), sr= M::ti();
   for(; l < r; l>>= 1, r>>= 1) {
    if(l & 1) sl= M::op(sl, d[l++]);
    if(r & 1) sr= M::op(d[--r], sr);
   }
   return M::op(sl, sr);
  }
  // 覆う節を分岐なしで集める。左は見つけた順 (左から右)、右は見つけた順 (右から左)。重い演算 (1 次関数の合成や
  // 行列の積) では、分岐の予測の外れが無くなるぶん、こちらが速い (procon-judge の yosupo-point-set-range-composite)。
  int L[32], R[32], nl= 0, nr= 0;
  for(; l < r; l>>= 1, r>>= 1) {
   L[nl]= l, nl+= l & 1, l+= l & 1;
   R[nr]= r - 1, nr+= r & 1, r-= r & 1;
  }
  T sl= M::ti(), sr= M::ti();
  for(int i= 0; i < nl; ++i) sl= M::op(sl, d[L[i]]);
  for(int i= 0; i < nr; ++i) sr= M::op(d[R[i]], sr);
  return M::op(sl, sr);
 }
 T all_prod() const {
  static_assert(MO, "all_prod はモノイドがあるときだけ");
  return d[1];
 }
 void apply(int l, int r, E x) {
  static_assert(AC, "apply は作用があるときだけ");
  if(l >= r) return;
  l+= sz, r+= sz;
  push_ends(l, r);
  for(int a= l, b= r, len= 1; a < b; a>>= 1, b>>= 1, len<<= 1) {
   if(a & 1) all_apply(a++, x, len);
   if(b & 1) all_apply(--b, x, len);
  }
  if constexpr(MO)
   for(int i= 1; i <= lg; ++i) {
    if(((l >> i) << i) != l) update(l >> i);
    if(((r >> i) << i) != r) update((r - 1) >> i);
   }
 }
 // check(prod(l, r)) が真になる最大の r (ACL と同じ。check(ti()) は真、r について単調)。
 template <class C> int max_right(int l, const C& check) {
  static_assert(MO, "max_right はモノイドがあるときだけ");
  assert(0 <= l && l <= n && check(M::ti()));
  if(l == n) return n;
  l+= sz;
  if constexpr(AC) push_path(l);
  T s= M::ti();
  int len= 1;
  do {
   while(!(l & 1)) l>>= 1, len<<= 1;
   if(!check(M::op(s, d[l]))) {
    while(l < sz) {
     if constexpr(AC) push(l, len);
     l<<= 1, len>>= 1;
     if(T t= M::op(s, d[l]); check(t)) s= t, ++l;
    }
    return std::min(l - sz, n);
   }
   s= M::op(s, d[l]), ++l;
  } while((l & -l) != l);
  return n;
 }
 // check(prod(l, r)) が真になる最小の l。
 template <class C> int min_left(int r, const C& check) {
  static_assert(MO, "min_left はモノイドがあるときだけ");
  assert(0 <= r && r <= n && check(M::ti()));
  if(r == 0) return 0;
  r+= sz;
  if constexpr(AC) push_path(r - 1);
  T s= M::ti();
  int len= 1;
  do {
   --r;
   while(r > 1 && (r & 1)) r>>= 1, len<<= 1;
   if(!check(M::op(d[r], s))) {
    while(r < sz) {
     if constexpr(AC) push(r, len);
     r= 2 * r + 1, len>>= 1;
     if(T t= M::op(d[r], s); check(t)) s= t, --r;
    }
    return r + 1 - sz;
   }
   s= M::op(d[r], s);
  } while((r & -r) != r);
  return 0;
 }
};
}  // namespace segment_tree_internal
// 速い木を neo/base/ds/range/segtree/ に持つ標準の構造体。前方宣言で名指しする (定義のヘッダは読まない)。
namespace monoid {
template <class V> struct Min;
template <class V> struct Max;
template <class V> struct Sum;
template <class V> struct AddMin;
template <class V> struct AddMax;
template <class V> struct AddSum;
template <class Z> struct AffineSum;
template <class Z> struct Affine;
template <class V> struct AssignSum;
template <class V> struct AssignMin;
template <class V> struct AssignMax;
template <class M> struct AssignProd;
template <class V> struct ChminChmaxAddSum;
}  // namespace monoid
namespace segment_tree_internal {
// 速い木を持つ標準の構造体か。そのヘッダを読んでいれば SegmentTree の特殊化が選ばれるので、ここへは来ない。
template <class M> struct has_fast_tree: std::false_type {};
template <class V> struct has_fast_tree<monoid::Min<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::Max<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::Sum<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AddMin<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AddMax<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AddSum<V>>: std::true_type {};
template <class Z> struct has_fast_tree<monoid::AffineSum<Z>>: std::true_type {};
template <class Z> struct has_fast_tree<monoid::Affine<Z>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AssignSum<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AssignMin<V>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::AssignMax<V>>: std::true_type {};
template <class M> struct has_fast_tree<monoid::AssignProd<M>>: std::true_type {};
template <class V> struct has_fast_tree<monoid::ChminChmaxAddSum<V>>: std::true_type {};
}  // namespace segment_tree_internal
// 標準の構造体のヘッダ (neo/base/ds/range/segtree/) は、この型を構造体ごとに特殊化して中身を替える。
// それ以外の構造体は、inv と commute を持つ可換な群 (作用なし、M::T が浮動小数点でない) なら 8 分の接頭辞積の
// 木 (segtree_group_internal::Wide)、どれでもなければ二分木の汎用の形で受ける。
template <class M> class SegmentTree: public std::conditional_t<segtree_group_internal::use_wide_group<M>, segtree_group_internal::Wide<M>, segment_tree_internal::Generic<M>> {
 static_assert(!segment_tree_internal::has_fast_tree<M>::value, "この構造体の速い木は neo/base/ds/range/segtree/ の、構造体と同じ名前のヘッダ (例: monoid::Min は segtree/Min.hpp) にあります。それを include するか、二分木でよければ BinarySegmentTree<M> と書いてください");
 using Base= std::conditional_t<segtree_group_internal::use_wide_group<M>, segtree_group_internal::Wide<M>, segment_tree_internal::Generic<M>>;
public:
 using Base::Base;
};
// 実装の名前。SegmentTree<M> を通さずに二分木を直接使いたいときの名前。
template <class M> using BinarySegmentTree= segment_tree_internal::Generic<M>;

// 区間代入と区間の積 monoid::AssignProd<M>。M は SegmentTree と同じモノイド (T、ti、op) で、可換でなくてよい
// (1 次関数の合成なら monoid::Composite、neo/base/ds/range/segtree/Composite.hpp)。作用は T の値の代入。
// SegmentTree に渡すと、二分木の遅延セグ木で、長さ 2^j の節に x を代入した値 x^{2^j} を、代入のたびに 2 乗を重ねて表に
// 作り、節の作用には表の位置を持たせる (procon-judge の yosupo-range-set-range-composite の lazy_pow)。表は代入が覆う節の
// いちばん高い段までだけ作り、配るときは子の段の冪を表から引くので、作用を当てるたびに冪を求め直さない。表は代入ごとに
// 段の数だけ伸びるので、32 MB (節の数の 4 倍より小さければそちら) を超えたら、残っている作用が引く分だけを新しい表へ
// 詰め直す (残る分は節の数の 2 倍以下)。
namespace segtree_assign_prod_internal {
using u32= unsigned;
template <class M> class Pow {
 using T= typename M::T;
 int n= 0, lg= 0, sz= 1;
 segment_tree_internal::Vec<T> d;  // 節 1..2sz-1 の値
 segment_tree_internal::Vec<u32> lz;  // 節 k (段 i >= 1) に残る代入の表の位置 (0 なら無し)。子孫は表の o + i - 1 以下を引く
 segment_tree_internal::Vec<T> pool;  // 代入 o の x^{2^j} を pool[o + j] に置く。位置 0 は使わない
 std::size_t cap= 0;   // 表がこの長さを超えたら詰め直す
 void update(int k) { d[k]= M::op(d[k << 1], d[k << 1 | 1]); }
 // 段 i の節 k の代入を子へ配る。
 void push(int k, int i) {
  if(const u32 o= lz[k]) {
   const T v= pool[o + i - 1];
   d[k << 1]= v, d[k << 1 | 1]= v;
   if(i > 1) lz[k << 1]= o, lz[k << 1 | 1]= o;
   lz[k]= 0;
  }
 }
 [[gnu::always_inline]] void push_ends(int l, int r) {
  for(int i= lg; i >= 1; --i) {
   if(((l >> i) << i) != l) push(l >> i, i);
   if(((r >> i) << i) != r) push((r - 1) >> i, i);
  }
 }
 void push_path(int p) {
  for(int i= lg; i >= 1; --i) push(p >> i, i);
 }
 // 残っている代入が引く分だけを新しい表へ詰める。節を根から順に見ると、同じ代入を引く節のうちいちばん高い段の節に
 // 先に当たるので、そこで段の数だけ写せば、それより下の節が引く分も含む。
 void compact() {
  segment_tree_internal::Vec<u32> to(pool.size(), 0);
  segment_tree_internal::Vec<T> np;
  np.reserve(2 * sz + 1);
  np.push_back(pool[0]);
  for(int k= 1; k < sz; ++k)
   if(const u32 o= lz[k]) {
    if(!to[o]) {
     const int i= lg - std::bit_width(unsigned(k)) + 1;
     to[o]= u32(np.size());
     np.insert(np.end(), pool.begin() + o, pool.begin() + o + i);
    }
    lz[k]= to[o];
   }
  pool.swap(np);
 }
 template <class F> void build(const F& init) {
  sz= std::bit_ceil(unsigned(std::max(n, 1))), lg= std::countr_zero(unsigned(sz));
  d.assign(2 * sz, M::ti());
  for(int i= 0; i < n; ++i) d[sz + i]= init(i);
  for(int k= sz - 1; k >= 1; --k) update(k);
  lz.assign(sz, 0);
  pool.assign(1, M::ti());
  // 詰め直したあとは節の数の 2 倍以下なので、節の数の 4 倍までは詰めない。T が小さいときは 32 MB まで伸ばす。
  cap= std::max<std::size_t>(4 * std::size_t(sz) + 64, (std::size_t(32) << 20) / sizeof(T));
 }
public:
 Pow()= default;
 explicit Pow(int n): n(n) {
  build([](int) { return M::ti(); });
 }
 Pow(int n, T x): n(n) {
  build([&](int) { return x; });
 }
 Pow(const std::vector<T>& a): n(a.size()) {
  build([&](int i) { return a[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<T, const F&, int>, int> = 0> Pow(int n, const F& init): n(n) { build(init); }
 int size() const { return n; }
 // 根に近い代入ほど新しいので、根から下りて初めに当たった代入の値を返す (書き込みなし)。
 T get(int i) {
  const int p= sz + i;
  for(int j= lg; j >= 1; --j)
   if(const u32 o= lz[p >> j]) return pool[o];
  return d[p];
 }
 T operator[](int i) { return get(i); }
 void set(int i, T x) {
  const int p= sz + i;
  push_path(p);
  d[p]= x;
  for(int k= p >> 1; k >= 1; k>>= 1) update(k);
 }
 void mul(int i, T x) { set(i, M::op(get(i), x)); }
 T prod(int l, int r) {
  l+= sz, r+= sz;
  push_ends(l, r);
  if constexpr(std::is_arithmetic_v<T>) {
   T sl= M::ti(), sr= M::ti();
   for(; l < r; l>>= 1, r>>= 1) {
    if(l & 1) sl= M::op(sl, d[l++]);
    if(r & 1) sr= M::op(d[--r], sr);
   }
   return M::op(sl, sr);
  }
  // 覆う節を分岐なしで集めてから、左と右の 2 本の鎖で畳む (汎用の形と同じ)。
  int L[32], R[32], nl= 0, nr= 0;
  for(; l < r; l>>= 1, r>>= 1) {
   L[nl]= l, nl+= l & 1, l+= l & 1;
   R[nr]= r - 1, nr+= r & 1, r-= r & 1;
  }
  T sl= M::ti(), sr= M::ti();
  for(int i= 0; i < nl; ++i) sl= M::op(sl, d[L[i]]);
  for(int i= 0; i < nr; ++i) sr= M::op(d[R[i]], sr);
  return M::op(sl, sr);
 }
 T all_prod() const { return d[1]; }
 // a[l..r) を x にする。
 void apply(int l, int r, T x) {
  if(l >= r) return;
  l+= sz, r+= sz;
  push_ends(l, r);
  if(pool.size() + lg + 2 > cap) compact();
  const u32 o= u32(pool.size());
  pool.push_back(x);
  for(int a= l, b= r, i= 0; a < b; a>>= 1, b>>= 1, ++i) {
   if(i) {
    const T p= pool.back();
    pool.push_back(M::op(p, p));
   }
   if(a & 1) {
    d[a]= pool[o + i];
    if(i) lz[a]= o;
    ++a;
   }
   if(b & 1) {
    --b;
    d[b]= pool[o + i];
    if(i) lz[b]= o;
   }
  }
  for(int i= 1; i <= lg; ++i) {
   if(((l >> i) << i) != l) update(l >> i);
   if(((r >> i) << i) != r) update((r - 1) >> i);
  }
 }
 // check(prod(l, r)) が真になる最大の r (ACL と同じ。check(ti()) は真、r について単調)。
 template <class C> int max_right(int l, const C& check) {
  assert(0 <= l && l <= n && check(M::ti()));
  if(l == n) return n;
  l+= sz;
  push_path(l);
  T s= M::ti();
  int i= 0;
  do {
   while(!(l & 1)) l>>= 1, ++i;
   if(!check(M::op(s, d[l]))) {
    while(l < sz) {
     push(l, i);
     l<<= 1, --i;
     if(T t= M::op(s, d[l]); check(t)) s= t, ++l;
    }
    return std::min(l - sz, n);
   }
   s= M::op(s, d[l]), ++l;
  } while((l & -l) != l);
  return n;
 }
 // check(prod(l, r)) が真になる最小の l。
 template <class C> int min_left(int r, const C& check) {
  assert(0 <= r && r <= n && check(M::ti()));
  if(r == 0) return 0;
  r+= sz;
  push_path(r - 1);
  T s= M::ti();
  int i= 0;
  do {
   --r;
   while(r > 1 && (r & 1)) r>>= 1, ++i;
   if(!check(M::op(d[r], s))) {
    while(r < sz) {
     push(r, i);
     r= 2 * r + 1, --i;
     if(T t= M::op(d[r], s); check(t)) s= t, --r;
    }
    return r + 1 - sz;
   }
   s= M::op(d[r], s);
  } while((r & -r) != r);
  return 0;
 }
};
}  // namespace segtree_assign_prod_internal
template <class M> class SegmentTree<monoid::AssignProd<M>>: public segtree_assign_prod_internal::Pow<M> {
public:
 using segtree_assign_prod_internal::Pow<M>::Pow;
};
// 実装の名前。SegmentTree<monoid::AssignProd<M>> の中身。
template <class M> using AssignProdTree= segtree_assign_prod_internal::Pow<M>;

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <new>
#include <span>
#include <utility>
#include <vector>
// 根付き木 (森でもよい) の骨格。頂点を、重い子を先にした行きがけ順の位置に並べ、道を O(log N) 個の位置の区間に、部分木を
// 1 つの区間に分ける。形の基本 (親、深さ、部分木の大きさ、子、重い子、位置と頂点の対応) と、軽い問い (lca、k 個上の祖先、
// 道の上の k 番目の頂点、深さ、距離、根を変えたときの部分木) を引ける。データ構造は持たない。
//   Tree(n, edges, root = 0): 無向の辺の列から。root を含む木は root を根にし、ほかの木の根は決めない。
//   Tree(par): 親の列から (根は par[v] < 0)。
// 作り方は、子が親より前に来る順を作り、その順で部分木の大きさと重い子を決め、逆順で位置を配る。無向の辺からは隣接を組まず、
// 頂点ごとに次数と隣の番号の xor を持って、次数 1 の頂点を葉から剥がす (剥がすときの xor が親)。親の列からは、p_i < i (根が 0)
// なら番号の大きい順をそのまま使い、そうでなければ子の CSR を組んで根から BFS する。子の CSR は、初めて children か
// child_count を呼んだときに組む。
// 位置ごとに、鎖の先頭の位置と先頭の親の位置 (根の鎖は -1) を 8 byte の組で持ち、lca と道の分け方は鎖を 1 本上がるたびに組を
// 1 つ読む。頂点ごとに位置と部分木の終わりを並べて持つ。procon-judge の yosupo-lca などで書き比べた形 (記録は algo-notes の notes/tree-queries.md)。
namespace hld_internal {
using u64= unsigned long long;
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。
template <class T> using Vec= std::vector<T, alloc_internal::AllocNoInit<T>>;
inline u64 chain(int head, int up) { return u64(unsigned(head)) | u64(unsigned(up)) << 32; }
inline int head_of(u64 c) { return int(unsigned(c)); }
inline int up_of(u64 c) { return int(c >> 32); }
}  // namespace hld_internal
class LCA;
template <class M> class PathProduct;
class Tree {
 friend class LCA;
 template <class M> friend class PathProduct;
 using u64= hld_internal::u64;
 int n= 0;
 // 配列はすべて buf の中に置く。同じ添字で引く配列の先頭が 2 MB 境界でそろわないよう、配列の間を 2 KB と 64 byte 空ける。
 hld_internal::Vec<u64> buf;
 u64* ch_= nullptr;   // 位置 → 鎖の先頭の位置 (下位 32 bit) と先頭の親の位置 (上位 32 bit、根の鎖は -1)
 int* pe_= nullptr;   // 頂点 v → pe_[2v] が位置、pe_[2v + 1] が部分木の終わり (半開区間)。部分木の問い合わせで 1 回だけ読む
 int* vert_= nullptr;  // 位置 → 頂点
 int* par_= nullptr;   // 頂点 → 親 (根は -1)
 int* dep_= nullptr;   // 頂点 → 深さ
 // 子の CSR は、初めて children か child_count を呼んだときに組む (組まない問題は確保も組み立てもしない)。
 mutable hld_internal::Vec<int> cbuf;  // cc_ が n + 1 個、cs_ が n 個
 mutable int* cc_= nullptr;            // 頂点 → 子の列の始まり。cc_[v] から cc_[v + 1] までが v の子
 mutable int* cs_= nullptr;            // 子の列 (位置の順、n 個)
 mutable bool cs_built_= false;
 static constexpr std::size_t GAP= (2048 + 64) / 8;  // u64 の個数
 static std::size_t words(int n) { return 2 * std::size_t(n) + 3 * ((std::size_t(n) + 1) / 2 + GAP) + 2 * GAP; }
 void bind() {
  if(buf.empty()) ch_= nullptr, pe_= vert_= par_= dep_= nullptr;
  else {
   u64* p= buf.data();
   ch_= p, p+= std::size_t(n) + GAP;
   pe_= reinterpret_cast<int*>(p), p+= std::size_t(n) + GAP;
   int** a[3]= {&vert_, &par_, &dep_};
   for(int** q: a) *q= reinterpret_cast<int*>(p), p+= (std::size_t(n) + 1) / 2 + GAP;
  }
  if(!cs_built_ || cbuf.empty()) cc_= cs_= nullptr;
  else cc_= cbuf.data(), cs_= cc_ + n + 1;
 }
 void alloc(int n_) { n= n_, buf.resize(words(n)), cs_built_= false, cbuf.clear(), bind(); }
 // 子の CSR を組む。位置の小さい順に子を配るので、v の子は位置の順に並ぶ (先頭は重い子)。
 void build_children() const {
  if(cs_built_ || n <= 0) return;
  cbuf.resize(2 * std::size_t(n) + 1);
  int* cc= cbuf.data(), *cs= cc + n + 1;
  std::fill(cc, cc + n + 1, 0);
  for(int i= 0; i < n; ++i) {
   const int p= par_[vert_[i]];
   if(p >= 0) ++cc[p + 1];
  }
  for(int v= 0; v < n; ++v) cc[v + 1]+= cc[v];
  for(int i= 0; i < n; ++i) {
   const int v= vert_[i], p= par_[v];
   if(p >= 0) cs[cc[p]++]= v;
  }
  for(int v= n; v--;) cc[v + 1]= cc[v];
  cc[0]= 0;
  cc_= cc, cs_= cs, cs_built_= true;
 }
 // ord は子が親より前に来る順で、末尾の nr 個が根 (ord[n - 1] の根が位置 0)。par_ は書いてあるとする。
 // work は 3n + 1 個の int の作業領域。
 void layout(const int* ord, int nr, int* work) {
  int *sz= work, *hb= work + n;  // hb[2v] = 子の部分木の大きさの最大、hb[2v + 1] = その子
  std::fill(sz, sz + n, 1), std::fill(hb, hb + 2 * std::size_t(n), 0);
  for(int i= 0; i < n - nr; ++i) {
   const int v= ord[i], p= par_[v], s= sz[v];
   sz[p]+= s;
   // 条件式で選ぶと gcc が分岐に戻すので、全ビットのマスクで選ぶ。
   const int c= -int(s > hb[2 * p]);
   hb[2 * p]= (s & c) | (hb[2 * p] & ~c), hb[2 * p + 1]= (v & c) | (hb[2 * p + 1] & ~c);
  }
  // 上から下へ位置を配る。sz[v] は v の位置を配ったあと、v の子を置く次の位置に書き換えて使い回す。
  int top= 0;
  for(int i= n; i-- > n - nr;) {
   const int v= ord[i], x= top;
   top+= sz[v];
   ch_[x]= hld_internal::chain(x, -1), pe_[2 * v]= x, pe_[2 * v + 1]= top, vert_[x]= v, dep_[v]= 0;
   sz[v]= x + 1 + hb[2 * v];
  }
  for(int i= n - nr; i--;) {
   const int v= ord[i], p= par_[v], pp= pe_[2 * p], nx= sz[p], s= sz[v];
   const int h= -int(hb[2 * p + 1] == v);  // v は p の子なので、hb[2p + 1] は p の本当の重い子
   const int x= ((pp + 1) & h) | (nx & ~h);
   sz[p]= nx + (s & ~h);
   const u64 hm= 0 - u64(h & 1), cp= ch_[pp];
   ch_[x]= (cp & hm) | (hld_internal::chain(x, pp) & ~hm);
   pe_[2 * v]= x, pe_[2 * v + 1]= x + s, vert_[x]= v, dep_[v]= dep_[p] + 1;
   sz[v]= x + 1 + hb[2 * v];
  }
 }
public:
 Tree()= default;
 Tree(const Tree& o): n(o.n), buf(o.buf), cbuf(o.cbuf), cs_built_(o.cs_built_) { bind(); }
 Tree(Tree&& o) noexcept: n(o.n), buf(std::move(o.buf)), cbuf(std::move(o.cbuf)), cs_built_(o.cs_built_) { bind(), o.n= 0, o.cs_built_= false, o.bind(); }
 Tree& operator=(const Tree& o) {
  if(this != &o) n= o.n, buf= o.buf, cbuf= o.cbuf, cs_built_= o.cs_built_, bind();
  return *this;
 }
 Tree& operator=(Tree&& o) noexcept {
  if(this != &o) n= o.n, buf= std::move(o.buf), cbuf= std::move(o.cbuf), cs_built_= o.cs_built_, bind(), o.n= 0, o.cs_built_= false, o.bind();
  return *this;
 }
 // 無向の辺の列から。森でもよい (辺の数は n - 木の数)。root を含む木は root を根にして位置 0 から置く。
 template <EdgeRange Es> Tree(int n_, const Es& edges, int root= 0) {
  alloc(n_);
  if(n <= 0) return;
  assert(0 <= root && root < n);
  hld_internal::Vec<int> tmp(4 * std::size_t(n) + 1);
  int *ord= tmp.data(), *work= ord + n, *dx= work + n;  // dx[2v] = 次数、dx[2v + 1] = 隣の番号の xor (work の後ろ 2n を使う)
  std::fill(dx, dx + 2 * std::size_t(n), 0);
  for(const auto& [a0, b0]: edges) {
   const int a= a0, b= b0;
   ++dx[2 * a], dx[2 * a + 1]^= b, ++dx[2 * b], dx[2 * b + 1]^= a;
  }
  dx[2 * root]+= 2;  // root は剥がさない
  std::fill(par_, par_ + n, -1);
  int k= 0;
  for(int v= 0; v < n; ++v)
   for(int u= v; dx[2 * u] == 1;) {
    const int p= dx[2 * u + 1];
    ord[k++]= u, par_[u]= p, dx[2 * u]= 0;
    dx[2 * p + 1]^= u, --dx[2 * p];
    u= p;
   }
  // 剥がれずに残った頂点が根。root を最後に置いて位置 0 にする。
  const int nr= n - k;
  assert(int(edges.size()) == k);  // 閉路があると剥がしきれない
  for(int v= n; v--;)
   if(par_[v] < 0 && v != root) ord[k++]= v;
  ord[k]= root;
  layout(ord, nr, work);
 }
 // 親の列から (根は par[v] < 0)。根が複数なら番号の小さい根の木から順に位置を配る。
 explicit Tree(const std::vector<int>& par) {
  alloc(int(par.size()));
  if(n <= 0) return;
  hld_internal::Vec<int> tmp(5 * std::size_t(n) + 2);
  int *ord= tmp.data(), *work= ord + n;
  std::copy(par.begin(), par.end(), par_);
  // p_i < i (根が 0) なら、番号の大きい順がそのまま子が親より前に来る順。分岐の無い and の積み上げで確かめる。
  bool ok= par[0] < 0;
  for(int i= 1; i < n; ++i) ok&= unsigned(par[i]) < unsigned(i);
  int nr= 1;
  if(ok) {
   for(int i= 0; i < n; ++i) ord[i]= n - 1 - i;
  } else {
   // 子の CSR を組み、根から BFS した順を ord の後ろから前へ置く (根は番号の小さい順に ord[n - 1] から)。
   int *st= work + 3 * std::size_t(n) + 1, *cs= work;  // st は n + 1 個 (tmp の末尾)、cs は n 個
   std::fill(st, st + n + 1, 0);
   for(int i= 0; i < n; ++i)
    if(par[i] >= 0) ++st[par[i] + 1];
   for(int i= 0; i < n; ++i) st[i + 1]+= st[i];
   for(int i= 0; i < n; ++i)
    if(par[i] >= 0) cs[st[par[i]]++]= i;
   int t= n;
   for(int v= 0; v < n; ++v)
    if(par[v] < 0) ord[--t]= v;
   nr= n - t;
   for(int i= n - 1; i >= t; --i) {
    const int v= ord[i];
    for(int j= v ? st[v - 1] : 0, e= st[v]; j < e; ++j) ord[--t]= cs[j];
   }
   assert(t == 0);  // 閉路があると根から届かない頂点が残る
  }
  layout(ord, nr, work);
 }
 int to_seq(int v) const { return pe_[2 * v]; }
 int to_vertex(int i) const { return vert_[i]; }
 std::size_t size() const { return n; }
 int parent(int v) const { return par_[v]; }
 // v を含む鎖の先頭の頂点。
 int head(int v) const { return vert_[hld_internal::head_of(ch_[pe_[2 * v]])]; }
 int root(int v) const {
  for(int x= pe_[2 * v];;) {
   const u64 c= ch_[x];
   if(hld_internal::up_of(c) < 0) return vert_[hld_internal::head_of(c)];
   x= hld_internal::up_of(c);
  }
 }
 bool connected(int u, int v) const { return root(u) == root(v); }
 // u が v の部分木にあるか。
 bool in_subtree(int u, int v) const {
  const int x= pe_[2 * u];
  return pe_[2 * v] <= x && x < pe_[2 * v + 1];
 }
 int subtree_size(int v) const { return pe_[2 * v + 1] - pe_[2 * v]; }
 // v の部分木の位置の半開区間 [l, r)。
 std::pair<int, int> subtree(int v) const { return {pe_[2 * v], pe_[2 * v + 1]}; }
 // v の子の数と、子の列 (位置の順。先頭は重い子)。子の列はこの木が生きている間だけ有効。
 int child_count(int v) const { build_children(); return cc_[v + 1] - cc_[v]; }
 std::span<const int> children(int v) const { build_children(); return {cs_ + cc_[v], std::size_t(cc_[v + 1] - cc_[v])}; }
 // 重い子 (部分木が最大の子)。子が無ければ -1。位置では v のすぐ次に置かれている。
 int heavy_child(int v) const { return pe_[2 * v + 1] - pe_[2 * v] > 1 ? vert_[pe_[2 * v] + 1] : -1; }
 // 根を root にしたときの v の部分木の位置の区間 (1 つか 2 つ)。範囲 for で回せる。
 class SubtreeRange {
  std::pair<int, int> r_[2];
  int k_= 0;
 public:
  SubtreeRange()= default;
  [[gnu::always_inline]] explicit SubtreeRange(std::pair<int, int> a): r_{a, a}, k_(1) {}
  [[gnu::always_inline]] SubtreeRange(std::pair<int, int> a, std::pair<int, int> b): r_{a, b}, k_(2) {}
  [[gnu::always_inline]] const std::pair<int, int>* begin() const { return r_; }
  [[gnu::always_inline]] const std::pair<int, int>* end() const { return r_ + k_; }
  [[gnu::always_inline]] int size() const { return k_; }
  [[gnu::always_inline]] std::pair<int, int> operator[](int i) const { return r_[i]; }
 };
 // 根を root にしたときの v の部分木。root が v の部分木の外 (別の木も含む) なら v の部分木の 1 区間、root が v の
 // 真の子孫なら、v から root へ向かう子 c の部分木を除いた [l, in(c)) と [out(c), r)。c が位置の最後の子なら後ろが空に
 // なるので 1 区間にする。O(log N)。
 SubtreeRange subtree(int v, int root) const {
  const int l= pe_[2 * v], r= pe_[2 * v + 1], x= pe_[2 * root];
  if(x <= l || r <= x) return SubtreeRange({l, r});
  const int c= la(root, dep_[root] - dep_[v] - 1), cl= pe_[2 * c], cr= pe_[2 * c + 1];
  return cr == r ? SubtreeRange({l, cl}) : SubtreeRange({l, cl}, {cr, r});
 }
 int depth(int v) const { return dep_[v]; }
 // 同じ木の 2 頂点の lca。鎖の先頭の位置が大きい方を上げる。
 int lca(int u, int v) const {
  int x= pe_[2 * u], y= pe_[2 * v];
  u64 a= ch_[x], b= ch_[y];
  while(hld_internal::head_of(a) != hld_internal::head_of(b)) {
   if(hld_internal::head_of(a) > hld_internal::head_of(b)) x= hld_internal::up_of(a), a= ch_[x];
   else y= hld_internal::up_of(b), b= ch_[y];
  }
  return vert_[std::min(x, y)];
 }
 // v の k 個上の祖先 (0 <= k <= depth(v))。
 int la(int v, int k) const {
  assert(0 <= k && k <= dep_[v]);
  for(int x= pe_[2 * v];;) {
   const u64 c= ch_[x];
   const int h= hld_internal::head_of(c);
   if(x - h >= k) return vert_[x - k];
   k-= x - h + 1, x= hld_internal::up_of(c);
  }
 }
 // u から v への道の k 番目 (u が 0 番目) の頂点。道が k より短ければ -1。
 int jump(int u, int v, int k) const {
  if(!k) return u;
  if(u == v) return -1;
  if(k == 1) return in_subtree(v, u) ? la(v, dep_[v] - dep_[u] - 1) : par_[u];
  const int w= lca(u, v), d_uw= dep_[u] - dep_[w], d_vw= dep_[v] - dep_[w];
  return k > d_uw + d_vw ? -1 : k <= d_uw ? la(u, k) : la(v, d_uw + d_vw - k);
 }
 int dist(int u, int v) const { return dep_[u] + dep_[v] - 2 * dep_[lca(u, v)]; }
 // u から v への道を位置の閉区間に分け、道の順に f(l, r) を呼ぶ。u から lca へ上る区間は l > r (位置 l から r へ向かう)、
 // lca から v へ下りる区間は l <= r。edge が真なら lca を除く (辺の値を子の頂点に置く使い方)。
 template <class F> void path(int u, int v, const F& f, bool edge= false) const {
  int x= pe_[2 * u], y= pe_[2 * v];
  u64 a= ch_[x], b= ch_[y];
  int dl[64], dr[64], k= 0;  // v の側の区間は下から見つかるので、積んでおいて最後に逆順で呼ぶ
  while(hld_internal::head_of(a) != hld_internal::head_of(b)) {
   if(hld_internal::head_of(a) > hld_internal::head_of(b)) f(x, hld_internal::head_of(a)), x= hld_internal::up_of(a), a= ch_[x];
   else dl[k]= hld_internal::head_of(b), dr[k++]= y, y= hld_internal::up_of(b), b= ch_[y];
  }
  if(x < y) f(x + edge, y);
  else if(y + edge <= x) f(x, y + edge);
  while(k--) f(dl[k], dr[k]);
 }
};


// 最後のグラフ (削除されない辺だけ) の二辺連結成分に縮約して橋の木を作り、木の頂点に 1 を置く。
// 操作を逆順に見て、削除を辺の追加に読み替え、u-v の道の木の辺を 0 にする (その辺はもう橋でない)。
// クエリは道の和で、残っている橋の本数になる。区間代入 0 と区間和は AssignProd<Sum<int>> で持つ。
struct Solver {
  int n;
  explicit Solver(int n) : n(n) {}
  static std::pair<int, int> key(int u, int v) { return u < v ? std::pair{u, v} : std::pair{v, u}; }
  std::vector<int> solve(const std::vector<std::array<int, 2>> &edges,
                         const std::vector<std::array<int, 3>> &ops) {
    // 削除される本数を数え、最後のグラフの辺を残す。多重辺でも、同じ辺の組の削除の数だけ落とせばよい。
    std::map<std::pair<int, int>, int> del;
    for (const auto &o : ops)
      if (o[0] == 0) ++del[key(o[1], o[2])];
    std::vector<std::array<int, 2>> fin;
    fin.reserve(edges.size());
    for (const auto &e : edges) {
      auto it = del.find(key(e[0], e[1]));
      if (it != del.end() && it->second > 0) --it->second;
      else fin.push_back(e);
    }
    const auto cc = two_edge_connected_components(n, fin);
    std::vector<std::array<int, 2>> te;
    for (const auto &e : fin)
      if (cc.comp[e[0]] != cc.comp[e[1]]) te.push_back({cc.comp[e[0]], cc.comp[e[1]]});
    const Tree tr(cc.count, te, 0);
    std::vector<int> init(tr.size(), 1);
    SegmentTree<monoid::AssignProd<monoid::Sum<int>>> seg(init);
    std::vector<int> ans;
    for (int i = (int)ops.size() - 1; i >= 0; --i) {
      const int u = cc.comp[ops[i][1]], v = cc.comp[ops[i][2]];
      if (ops[i][0] == 0) {
        tr.path(u, v, [&](int l, int r) { seg.apply(std::min(l, r), std::max(l, r) + 1, 0); }, true);
      } else {
        int s = 0;
        tr.path(u, v, [&](int l, int r) { s += seg.prod(std::min(l, r), std::max(l, r) + 1); }, true);
        ans.push_back(s);
      }
    }
    std::reverse(ans.begin(), ans.end());
    return ans;
  }
};
