#pragma once
// 区間クエリの木を M の法則で選ぶ口の試作。名前と口は仮で、採るかどうかは未定。
// 中の構造は、NeoLibrary に具体的な型の特殊化があるもの、inv と commute を持つ可換な群、汎用の二分木の順に選ぶ。
//   具体的な型: SegmentTree<M> が汎用の形 (segment_tree_internal::Generic) でなければ、その特殊化を使う。
//               monoid::Sum の 8 分木など。特殊化のヘッダを include した提出だけで効く。
//   可換な群:   M が inv と commute を名乗れば GroupWide。8 個ずつの塊の接頭辞積を段ごとに持ち、
//               区間は inv(prefix(l)) と prefix(r) の積で出し、1 点の更新は塊の中で後ろの接頭辞へ x を掛ける。
//   汎用:       どちらでもなければ SegmentTree<M> の二分木。
// 口は SegmentTree と同じ: 構築 (n / n, x / vector / init のラムダ)、size、get、operator[]、set、mul、
// prod、all_prod、max_right、min_left。GroupWide の問いは const で呼べる (SegmentTree は作用があるので
// 非 const だが、こちらは遅延を持たない)。
// 設計の考え方は algo-notes の notes/neo-library-algebra.md の「区間クエリの口と view」の「法則と構造の対応」。
#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/concepts.hpp"
#include "neo/base/core/util/alloc.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
namespace lawtree {
namespace detail {
constexpr int LB= 3, B= 1 << LB;
// resize で値を埋めない確保 (表は作る段でどの項目も書く)。NeoLibrary の Sum.hpp と同じ形。
template <class T> struct AllocNoInit: alloc_internal::Alloc<T> {
 template <class U> struct rebind {
  using other= AllocNoInit<U>;
 };
 AllocNoInit()= default;
 template <class U> AllocNoInit(const AllocNoInit<U>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const AllocNoInit<U>&) const { return true; }
};
}  // namespace detail
// 可換な群 M の 8 分の接頭辞積の木 (NeoLibrary の Sum.hpp の Wide と同じ形で、値と演算を M から取る)。
// 段 h の表の f 番目には、f と同じ塊 (8 個ずつ) の中で f より前にある子の積を持ち、[0, r) の積は
// 段ごとに表の (r >> 3h) 番目を 1 つずつ掛けて足す。1 点の積み込みは、段ごとに塊の後ろ側の接頭辞へ x を掛ける。
// 値は M::T のまま持ち、積は M::op、差は M::inv で出す。和の Wide は u64 の桁あふれのまま足して差で戻すが、
// こちらは値そのものを持つので、途中の積が T の範囲を超える入力では M::op のあふれのままになる
// (符号付きの足し算なら未定義。T の範囲に収まる答えが出るのは、途中の積も T に収まるときだけ)。
template <class M> class GroupWide {
 using T= typename M::T;
 int n= 0, H= 0;
 std::size_t loff[24]= {};  // 段 h の表は mem の loff[h] から (写しても壊れないよう、ポインタでなくずれで持つ)
 std::vector<T, detail::AllocNoInit<T>> mem;
 template <class F> void build(const F& init) {
  const std::size_t N= n;
  H= 1;
  while((N >> (H * detail::LB)) != 0) ++H;
  std::size_t total= 0;
  for(int h= 0; h < H; ++h) loff[h]= total, total+= ((N >> ((h + 1) * detail::LB)) + 1) << detail::LB;
  mem.resize(total);
  T* lv[24];
  for(int h= 0; h < H; ++h) lv[h]= mem.data() + loff[h];
  // 段 0 は塊の中の左からの積で、init から直接書く。段 h + 1 の子の値は段 h の塊の積で、cur に残して下から順に作る。
  const std::size_t m0= ((N >> detail::LB) + 1) << detail::LB, full= N & ~std::size_t(detail::B - 1);
  std::vector<T> cur(m0 >> detail::LB), nxt;
  for(std::size_t f= 0; f < full; f+= detail::B) {
   T s= M::ti();
   for(int j= 0; j < detail::B; ++j) {
    lv[0][f + j]= s;
    s= M::op(s, init(int(f + j)));
   }
   cur[f >> detail::LB]= s;
  }
  for(std::size_t f= full; f < m0; f+= detail::B) {
   T s= M::ti();
   for(int j= 0; j < detail::B; ++j) {
    lv[0][f + j]= s;
    if(f + j < N) s= M::op(s, init(int(f + j)));
   }
   cur[f >> detail::LB]= s;
  }
  for(int h= 1; h < H; ++h) {
   const std::size_t m= ((N >> ((h + 1) * detail::LB)) + 1) << detail::LB;
   nxt.assign(m >> detail::LB, M::ti());
   for(std::size_t f= 0; f < m; ++f) {
    const std::size_t j= f & (detail::B - 1);
    if(j != 0) lv[h][f]= M::op(lv[h][f - 1], f - 1 < cur.size() ? cur[f - 1] : M::ti());
    else lv[h][f]= M::ti();
    if(j == detail::B - 1) nxt[f >> detail::LB]= M::op(lv[h][f], f < cur.size() ? cur[f] : M::ti());
   }
   cur.swap(nxt);
  }
 }
 const T* L(int h) const { return mem.data() + loff[h]; }
 T* L(int h) { return mem.data() + loff[h]; }
 [[gnu::always_inline]] T prefix(int r) const {
  T s= M::ti();
  for(int h= 0; h < H; ++h) s= M::op(s, L(h)[std::size_t(r) >> (h * detail::LB)]);
  return s;
 }
public:
 GroupWide()= default;
 explicit GroupWide(int n): n(n) {
  build([](int) { return M::ti(); });
 }
 GroupWide(int n, T x): n(n) {
  build([&](int) { return x; });
 }
 GroupWide(const std::vector<T>& v): n(v.size()) {
  build([&](int i) { return v[i]; });
 }
 template <class F, std::enable_if_t<std::is_invocable_r_v<T, const F&, int>, int> = 0> GroupWide(int n, const F& init): n(n) { build(init); }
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
   const std::size_t c= std::size_t(p) >> (h * detail::LB);
   T* blk= L(h) + ((c >> detail::LB) << detail::LB);
   const int j0= int(c & (detail::B - 1));
   for(int j= 0; j < detail::B; ++j) blk[j]= M::op(blk[j], j > j0 ? x : M::ti());
  }
 }
 // [l, r) の積。2 つの接頭辞を同じループで読む。
 [[gnu::always_inline]] T prod(int l, int r) const {
  T pl= M::ti(), pr= M::ti();
  for(int h= 0; h < H; ++h) {
   const std::size_t sh= h * detail::LB;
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
   const int sh= h * detail::LB;
   const std::size_t start= b << (sh + detail::LB);
   int jb= 0;
   for(int j= 1; j < detail::B; ++j) {
    const std::size_t x= start + (std::size_t(j) << sh);
    if(x > std::size_t(n)) break;
    if(x > std::size_t(l) && !check(M::op(M::inv(base), M::op(acc, L(h)[(b << detail::LB) + j])))) break;
    jb= j;
   }
   if(h == 0) return int(start + jb);
   acc= M::op(acc, L(h)[(b << detail::LB) + jb]);
   b= (b << detail::LB) + jb;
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
   const int sh= h * detail::LB;
   const std::size_t start= b << (sh + detail::LB);
   int jf= 0;  // 塊の始まり (j = 0) はいつも偽
   for(int j= detail::B - 1; j >= 1; --j) {
    const std::size_t x= start + (std::size_t(j) << sh);
    if(x >= std::size_t(r)) continue;
    if(check(M::op(M::inv(M::op(acc, L(h)[(b << detail::LB) + j])), top))) continue;
    jf= j;
    break;
   }
   if(h == 0) return int(start + jf + 1);
   acc= M::op(acc, L(h)[(b << detail::LB) + jf]);
   b= (b << detail::LB) + jf;
  }
 }
};
namespace detail {
// 選ばれた構造の札 (static_assert で振り分けを見るために外から読めるようにしてある)。
struct UseSpecialized {};
struct UseWide {};
struct UseGeneric {};
// SegmentTree<M> が汎用の形でない (NeoLibrary に具体的な型の特殊化がある) か。
template <class M> inline constexpr bool specialized_v= !std::is_base_of_v<segment_tree_internal::Generic<M>, SegmentTree<M>>;
template <class M> inline constexpr bool wide_v= !specialized_v<M> && Group<M> && Commutative<M>;
template <class M> struct Choice {
 using type= std::conditional_t<specialized_v<M>, UseSpecialized, std::conditional_t<wide_v<M>, UseWide, UseGeneric>>;
};
}  // namespace detail
// M で選ばれる構造の札。
template <class M> using ChoiceType= typename detail::Choice<M>::type;
template <class M> using LawSegmentTree= std::conditional_t<detail::specialized_v<M>, SegmentTree<M>, std::conditional_t<detail::wide_v<M>, GroupWide<M>, SegmentTree<M>>>;
}  // namespace lawtree
