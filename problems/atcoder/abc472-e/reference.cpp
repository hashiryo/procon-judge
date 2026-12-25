// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。出力の正しさは checker.cpp が入力のグラフと照らして確かめる。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の find_odd_cycle (neo/algo/decide/graph/find_odd_cycle.hpp) を使う。各ケースについて
// 奇数長の閉路があれば頂点の列を 1 つ出し、無ければ -1 を出す。入出力は NeoLibrary の Scanner と Printer。
#include <array>
#include <vector>
#include <optional>
#include <vector>
// 閉路を 1 つ返す。頂点は 0 から n - 1、辺は es の番号で返す。多重辺、自己ループがあってよい。閉路が無ければ std::nullopt。
//   find_cycle_directed(n, es)   辺 i は es[i] の [0] から [1] へ向かう。
//   find_cycle_undirected(n, es) 無向。同じ辺を往復するだけのものは閉路にしない (多重辺の 2 本は長さ 2 の閉路)。
// どちらも O(n + m)。有向は深さ優先でたどり、いま道の上にある頂点へ戻る辺を見つけたら、その頂点からの道と戻る辺を返して打ち切る。
// 無向は次数 1 の葉を順に削る。隣接を作らず、頂点ごとの次数と隣の頂点の XOR だけで葉の相手が分かる。全部削れれば閉路は無い。
// 残った頂点はどれも 2 本以上の辺を持つので、頂点ごとに 2 本だけ覚え、来た辺と違う方へ進むと閉路に着く。
// 隣接を作る深さ優先より、procon-judge の cycle-detection-undirected で x64 の最大が 42 ms から 26 ms になった。
#include <optional>
#include <ranges>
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
#include <cstring>
#include <span>
#include <vector>
// グラフの隣接 (CSR)。辺の並び (vector<Edge>、vector<array<int, 2>>、vector<pair<int, int>> など) から、頂点ごとの
// 隣接を数え上げのソートで組む。向きは組むときに選ぶ。どの向きでも、辺を後ろから置くので、頂点の隣接は辺の番号の
// 昇順になる。重みはここに持たせず、辺の番号で引く別の配列にする (csr_gather で CSR の並びに写せる)。
//   Dir:      both (無向。両端から)、forward (u から v へ)、backward (v から u へ)。
//   CSR<T>:   start (n + 1 個) と dat。adj[v] が頂点 v の隣接の範囲 (span) で、size() は頂点の数。
//   Arc:      (隣の頂点, 辺の番号)。adjacency_arc の CSR の要素。
//   build_csr: 汎用の組み立て。start に n + 1 個、dat に (both なら 2m、ほかは m) 個を書く版と、CSR<T> を返す版。
//              start の型と、辺を絞る述語 (skip_none 以外) を選べる。
//   adjacency_vertex / adjacency_edge / adjacency_arc: 隣の頂点 / 辺の番号 / (隣の頂点, 辺の番号) の CSR。
//   csr_gather: 辺ごとの値 (重みなど) を、辺の番号の CSR の並びに写した配列を作る。
enum class Dir { both, forward, backward };
template <class T> struct CSR {
 std::vector<int> start;  // n + 1 個。頂点 v の隣接は start[v] 以上 start[v + 1] 未満
 std::vector<T> dat;
 int size() const { return start.empty() ? 0 : int(start.size()) - 1; }
 std::span<const T> operator[](int v) const { return {dat.data() + start[v], std::size_t(start[v + 1] - start[v])}; }
 std::span<T> operator[](int v) { return {dat.data() + start[v], std::size_t(start[v + 1] - start[v])}; }
};
// (隣の頂点, 辺の番号)
struct Arc {
 int to, id;
};
// 数え上げのソートで CSR を組む。es の要素 e は構造化束縛で [u, v] に分けられる型。
// start に n + 1 個、dat に (both なら 2m、ほかは m) 個を書く。頂点 x の隣接は start[x] 以上 start[x + 1] 未満で、
// val(i, from, to) が dat に置く値 (頂点の CSR なら to、辺の番号の CSR なら i)。start の型 I は呼ぶ側が選ぶ
// (u32 の作業領域に書くときは unsigned)。skip(i, u, v) が真の辺は、数える所でも置く所でも飛ばす。
struct skip_none {
 bool operator()(std::size_t, int, int) const { return false; }
};
template <Dir D, class T, class I, EdgeRange Es, class Val, class Skip>
void build_csr(int n, const Es& es, Val val, Skip skip, I* start, T* dat) {
 std::memset(start, 0, std::size_t(n + 1) * sizeof(I));
 std::size_t i= 0;
 for(const auto& e: es) {
  const auto& [u, v]= e;
  if(skip(i++, u, v)) continue;
  if constexpr(D != Dir::backward) ++start[u];
  if constexpr(D != Dir::forward) ++start[v];
 }
 for(int x= 0; x < n; ++x) start[x + 1]+= start[x];
 for(i= es.size(); i--;) {
  const auto& [u, v]= es[i];
  if(skip(i, u, v)) continue;
  if constexpr(D != Dir::backward) dat[--start[u]]= val(i, u, v);
  if constexpr(D != Dir::forward) dat[--start[v]]= val(i, v, u);
 }
}
// 述語を渡さない版。どの辺も飛ばさない (skip_none)。
template <Dir D, class T, class I, EdgeRange Es, class Val>
void build_csr(int n, const Es& es, Val val, I* start, T* dat) {
 build_csr<D, T, I, Es, Val, skip_none>(n, es, val, skip_none{}, start, dat);
}
// 上の CSR を vector で持つ型で返す。
template <Dir D, class T, EdgeRange Es, class Val>
CSR<T> build_csr(int n, const Es& es, Val val) {
 CSR<T> r;
 r.start.resize(n + 1);
 r.dat.resize(std::size_t(D == Dir::both ? 2 : 1) * es.size());
 build_csr<D, T>(n, es, val, r.start.data(), r.dat.data());
 return r;
}
template <EdgeRange Es>
CSR<int> adjacency_vertex(int n, const Es& es, Dir d) {
 auto val= [](std::size_t, int, int to) { return to; };
 if(d == Dir::both) return build_csr<Dir::both, int>(n, es, val);
 if(d == Dir::forward) return build_csr<Dir::forward, int>(n, es, val);
 return build_csr<Dir::backward, int>(n, es, val);
}
template <EdgeRange Es>
CSR<int> adjacency_edge(int n, const Es& es, Dir d) {
 auto val= [](std::size_t i, int, int) { return int(i); };
 if(d == Dir::both) return build_csr<Dir::both, int>(n, es, val);
 if(d == Dir::forward) return build_csr<Dir::forward, int>(n, es, val);
 return build_csr<Dir::backward, int>(n, es, val);
}
template <EdgeRange Es>
CSR<Arc> adjacency_arc(int n, const Es& es, Dir d) {
 auto val= [](std::size_t i, int, int to) { return Arc{to, int(i)}; };
 if(d == Dir::both) return build_csr<Dir::both, Arc>(n, es, val);
 if(d == Dir::forward) return build_csr<Dir::forward, Arc>(n, es, val);
 return build_csr<Dir::backward, Arc>(n, es, val);
}
// 辺の番号で引く値 (重みなど) を、辺の番号の CSR (adjacency_edge の結果) の並びに写した配列を作る。
// 隣接をなめながら重みも読めるようにする。
template <class T>
std::vector<T> csr_gather(const CSR<int>& ids, const std::vector<T>& values) {
 std::vector<T> r(ids.dat.size());
 for(std::size_t k= 0; k < r.size(); ++k) r[k]= values[ids.dat[k]];
 return r;
}

struct Cycle {
 std::vector<int> vertex;  // 長さ k。vertex[i] から vertex[(i + 1) % k] へ辺 edge[i] で進む。頂点は相異なる
 std::vector<int> edge;    // 長さ k。辺の番号
};
namespace find_cycle_internal {
// 頂点の状態。char の配列に書くと、GCC はほかの配列の先頭も読み直すので、別の型にする。
enum class State : unsigned char { unseen, on_path, done };
inline std::optional<Cycle> search(const CSR<Arc>& g) {
 struct Parent {
  int v, next;  // 道の上の親と、そこで次に見る g.dat の位置。子へ進んだ辺は g.dat[next - 1]
 };
 const int n= g.size();
 std::vector<State> state(n, State::unseen);
 std::vector<Parent> st;  // いまの頂点より上の道
 st.reserve(n);
 const int* const start= g.start.data();
 const Arc* const dat= g.dat.data();
 for(int s= 0; s < n; ++s) {
  if(state[s] != State::unseen) continue;
  state[s]= State::on_path;
  int v= s, next= start[s], end= start[s + 1];  // いまの頂点と、まだ見ていない辺の範囲
  while(true) {
   if(next == end) {
    state[v]= State::done;
    if(st.empty()) break;
    v= st.back().v, next= st.back().next, end= start[v + 1], st.pop_back();
    continue;
   }
   const Arc a= dat[next++];
   const State t= state[a.to];
   if(t == State::done) continue;
   if(t == State::on_path) {
    Cycle c;
    int k= int(st.size());
    if(a.to != v) do
      --k;
     while(st[k].v != a.to);
    for(int i= k; i < int(st.size()); ++i) c.vertex.push_back(st[i].v), c.edge.push_back(dat[st[i].next - 1].id);
    c.vertex.push_back(v), c.edge.push_back(a.id);
    return c;
   }
   state[a.to]= State::on_path, st.push_back({v, next});
   v= a.to, next= start[v], end= start[v + 1];
  }
 }
 return std::nullopt;
}
// 無向の本体。n 頂点と、端点を構造化束縛で取り出せる辺の並び es。
template <class Es> std::optional<Cycle> peel(int n, const Es& es) {
 struct Node {
  int deg, nb;  // 残っている辺の数と、その相手の XOR
 };
 const int m= int(std::ranges::size(es));
 std::vector<Node> node(n, Node{0, 0});
 std::vector<int> q(n);
 for(int i= 0; i < m; ++i) {
  const auto& [a, b]= es[i];
  ++node[a].deg, node[a].nb^= int(b);
  ++node[b].deg, node[b].nb^= int(a);
 }
 int tail= 0;
 for(int v= 0; v < n; ++v)
  if(node[v].deg == 1) q[tail++]= v;
 // 待ち行列の先の頂点とその相手を先に読み、キャッシュミスを重ねる。待ち行列の頂点の nb は、相手か 0 のどちらか。
 for(int head= 0; head < tail; ++head) {
  if(head + 8 < tail) __builtin_prefetch(&node[q[head + 8]], 1);
  if(head + 4 < tail) __builtin_prefetch(&node[node[q[head + 4]].nb], 1);
  const int v= q[head];
  if(node[v].deg != 1) continue;  // 相手が先に削られて孤立した
  const int u= node[v].nb;
  node[v].deg= 0, --node[u].deg, node[u].nb^= v;
  if(node[u].deg == 1) q[tail++]= u;
 }
 int cur= 0;
 while(cur < n && node[cur].deg == 0) ++cur;
 if(cur == n) return std::nullopt;
 // 残った辺を頂点ごとに 2 本まで覚える (自己ループは 2 本とも同じ辺になる)。通った頂点は w0 を -1 にする。
 struct Slot {
  int e0, w0, e1, w1;
 };
 std::vector<Slot> slot(n, Slot{-1, -1, -1, -1});
 const auto add= [&](int v, int i, int w) {
  Slot& s= slot[v];
  if(s.e0 < 0) s.e0= i, s.w0= w;
  else if(s.e1 < 0) s.e1= i, s.w1= w;
 };
 for(int i= 0; i < m; ++i) {
  const auto& [a, b]= es[i];
  if(node[a].deg > 0 && node[b].deg > 0) add(int(a), i, int(b)), add(int(b), i, int(a));
 }
 Cycle c;
 int from= -1;
 while(slot[cur].w0 >= 0) {
  const Slot s= slot[cur];
  slot[cur].w0= -1;
  const bool second= s.e0 == from;
  from= second ? s.e1 : s.e0;
  c.vertex.push_back(cur), c.edge.push_back(from);
  cur= second ? s.w1 : s.w0;
 }
 // 歩いた道のうち、最後の頂点が前に通った所からが閉路。
 int k= int(c.vertex.size()) - 1;
 while(c.vertex[k] != cur) --k;
 c.vertex.erase(c.vertex.begin(), c.vertex.begin() + k), c.edge.erase(c.edge.begin(), c.edge.begin() + k);
 return c;
}
}  // namespace find_cycle_internal
template <EdgeRange Es> std::optional<Cycle> find_cycle_directed(int n, const Es& es) { return find_cycle_internal::search(adjacency_arc(n, es, Dir::forward)); }
template <EdgeRange Es> std::optional<Cycle> find_cycle_undirected(int n, const Es& es) { return find_cycle_internal::peel(n, es); }

// 無向グラフ (n 頂点、辺の並び es) の奇数長の閉路を 1 つ返す。閉路が無ければ std::nullopt。
// 辺 i は es[i] の 2 頂点を結ぶ。返す Cycle は find_cycle.hpp と同じ形で、vertex と edge の長さ k は奇数、
// vertex の頂点は相異なり、vertex[i] から vertex[(i + 1) % k] へ辺 edge[i] で進む。
// 自己ループは長さ 1 の閉路、同じ 2 頂点を結ぶ 2 本の辺は長さ 2 (偶数なので奇数長の閉路にはしない)。
// 多重辺と自己ループがあってよい。幅優先探索で根からの深さの偶奇で 2 色に塗り、辺の両端の色が同じになったら、
// その辺と幅優先木の道を合わせて閉路にする。木の道は偶数長なので、辺を 1 本足すと奇数長になる。O(n + m)。
template <EdgeRange Es> std::optional<Cycle> find_odd_cycle(int n, const Es& es) {
 const CSR<Arc> g= adjacency_arc(n, es, Dir::both);
 std::vector<int> depth(n, -1), par_v(n, -1), par_e(n, -1), q(n);
 int head= 0, tail= 0;
 for(int root= 0; root < n; ++root) {
  if(depth[root] >= 0) continue;
  depth[root]= 0, q[tail++]= root;
  while(head < tail) {
   const int u= q[head++];
   const int du= depth[u];
   for(const Arc arc: g[u]) {
    const int v= arc.to;
    if(depth[v] < 0) {
     depth[v]= du + 1, par_v[v]= u, par_e[v]= arc.id, q[tail++]= v;
     continue;
    }
    if((depth[v] & 1) != (du & 1)) continue;
    // 辺 (u, v) の両端の色が同じ。木の道 u -> lca -> v にこの辺を足すと奇数長の閉路になる。
    std::vector<int> up_v, up_e, down_v, down_e;
    int a= u, b= v;
    while(depth[a] > depth[b]) up_v.push_back(a), up_e.push_back(par_e[a]), a= par_v[a];
    while(depth[b] > depth[a]) down_v.push_back(b), down_e.push_back(par_e[b]), b= par_v[b];
    while(a != b) {
     up_v.push_back(a), up_e.push_back(par_e[a]), a= par_v[a];
     down_v.push_back(b), down_e.push_back(par_e[b]), b= par_v[b];
    }
    up_v.push_back(a);
    Cycle c;
    c.vertex.reserve(up_v.size() + down_v.size());
    c.edge.reserve(up_v.size() + down_v.size());
    for(const int x: up_v) c.vertex.push_back(x);
    for(int i= int(down_v.size()) - 1; i >= 0; --i) c.vertex.push_back(down_v[i]);
    for(const int e: up_e) c.edge.push_back(e);
    for(int i= int(down_e.size()) - 1; i >= 0; --i) c.edge.push_back(down_e[i]);
    c.edge.push_back(arc.id);
    return c;
   }
  }
 }
 return std::nullopt;
}

// 出力を速く書く道具。64 KiB の領域に溜めて、いっぱいになったら fwrite で流す。
// out << x、out.print(a, b, c) (空白で区切って最後に改行)、out.print_lines(v) (要素を 1 行に 1 つずつ)、out.flush() を使う。
// 破棄のときに flush するが、exit() で終えると破棄が走らず、溜めた分が残るので、そのときは先に flush() すること。
// 書ける型は、整数 (64 bit までと __int128)、char、const char*、std::string、std::string_view、浮動小数点数、
// void write(std::string&) const を持つ型 (BigInt、GF2p64 など)、out に << で書く void write(Out&) const を持つ型 (幾何の型)、
// 法を持つ整数の型 (ZMod など。write があっても val() を整数として書く)、これらの std::pair と std::tuple (空白で区切る)、
// data() と size() を持つ並び (std::vector、std::array、std::span。要素を空白で区切る)。
// 浮動小数点数は既定で、その型で往復して同じ値に戻る最短の %g で書く (out.shortest())。out.fixed(k) で小数 k 桁の固定の形に変えられる。
// std::to_chars が浮動小数点数を受ける処理系では to_chars で書き、無いときは固定の形を snprintf("%.*f")、最短の形を %g の探索に落とす。
// printf や std::cout と混ぜると順序が入れ替わるので、混ぜないこと。
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <charconv>
#include <memory>
#ifndef NEO_PRINTER_TO_CHARS
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
#define NEO_PRINTER_TO_CHARS 1
#else
#define NEO_PRINTER_TO_CHARS 0
#endif
#endif
class Printer;
namespace printer_internal {
// 2 桁ずつ表から写して、整数を速く書く。
inline constexpr char digits2[] =
    "00010203040506070809101112131415161718192021222324252627282930313233343536373839"
    "40414243444546474849505152535455565758596061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";
// 書き先は 21 byte 以上あけること (64 bit の最小値で 20 文字)。終端の次の位置を返す。
// 桁の数を先に求め、下の桁から 2 桁ずつ書く。
inline char* put_u64(char* p, unsigned long long u) {
 if (u < 10) return *p= char('0' + u), p + 1;
 static constexpr unsigned long long pow10[20]= {1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull, 1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull, 100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull, 1000000000000000000ull, 10000000000000000000ull};
 const int t= ((64 - __builtin_clzll(u)) * 1233) >> 12;  // log10(2) ≈ 1233 / 4096 なので、桁の数は t か t + 1
 char *const e= p + t + (u >= pow10[t]), *q= e;
 for (; u >= 100; u/= 100) q-= 2, std::memcpy(q, digits2 + 2 * (u % 100), 2);
 if (u >= 10) std::memcpy(q - 2, digits2 + 2 * u, 2);
 else q[-1]= char('0' + u);
 return e;
}
inline char* put_int(char* p, long long x) {
 if (x < 0) {
  *p++= '-';
  return put_u64(p, 0ull - (unsigned long long)x);
 }
 return put_u64(p, (unsigned long long)x);
}
#ifdef __SIZEOF_INT128__
// x (10^8 未満) を、先頭の 0 も書く 8 桁にして p に書く。
inline void put8(char* p, unsigned x) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long v= x / 10000 | (unsigned long long)(x % 10000) << 32;  // 4 桁ずつ (上の桁を下の byte に)
 const unsigned long long h= (v * 10486 >> 20) & 0x0000007f0000007full;   // 各 32 bit を 100 で割る
 v= h | (v - h * 100) << 16;
 const unsigned long long t= (v * 103 >> 10) & 0x000f000f000f000full;  // 各 16 bit を 10 で割る
 v= (t | (v - t * 10) << 8) | 0x3030303030303030ull;
 std::memcpy(p, &v, 8);
#else
 for (int i= 6; i >= 0; i-= 2, x/= 100) std::memcpy(p + i, digits2 + 2 * (x % 100), 2);
#endif
}
// 書き先は 39 byte 以上あけること (128 bit の最大値で 39 文字)。10^19 で割った商を先に書き、余りを 19 桁で続ける。
// 128 bit の割り算の呼び出し (__udivti3) を避け、10^19 の逆数を掛けて商を求める (Möller と Granlund の 2 語を 1 語で割る方法)。
inline char* put_u128(char* p, unsigned __int128 u) {
 if (!(u >> 64)) return put_u64(p, (unsigned long long)u);
 constexpr unsigned long long E19= 10000000000000000000ull;  // 2^63 より大きいので、そのまま正規化されている
 constexpr unsigned long long INV= (unsigned long long)(~(unsigned __int128)0 / E19 - ((unsigned __int128)1 << 64));
 unsigned long long h= (unsigned long long)(u >> 64);
 const unsigned long long lo= (unsigned long long)u, qh= h >= E19;
 if (qh) h-= E19;
 const unsigned __int128 m= (unsigned __int128)INV * h + ((unsigned __int128)h << 64 | lo);
 unsigned long long q= (unsigned long long)(m >> 64) + 1, r= lo - q * E19;
 if (r > (unsigned long long)m) --q, r+= E19;
 if (r >= E19) ++q, r-= E19;
 p= put_u128(p, (unsigned __int128)qh << 64 | q);
 const unsigned long long top= r / 10000000000000000ull, rest= r % 10000000000000000ull;  // 3 桁と 16 桁
 p[0]= char('0' + top / 100), std::memcpy(p + 1, digits2 + 2 * (top % 100), 2);
 put8(p + 3, unsigned(rest / 100000000)), put8(p + 11, unsigned(rest % 100000000));
 return p + 19;
}
#endif
// その型で往復して同じ値に戻る最短の形 (%g の最短) で書く。書いた長さを返す。
// std::to_chars が浮動小数点数を受ける処理系では to_chars の shortest を使う。
inline int format_shortest(char* buf, float x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 9; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, double(x));
  if (std::strtof(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.9g", double(x));
}
inline int format_shortest(char* buf, double x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 17; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, x);
  if (std::strtod(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.17g", x);
}
inline int format_shortest(char* buf, long double x) {
 // to_chars の long double は処理系によって無いので、いつも %Lg を探す。
 for (int p= 1; p <= 21; ++p) {
  const int n= std::snprintf(buf, 32, "%.*Lg", p, x);
  if (std::strtold(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.21Lg", x);
}
// 小数 k 桁の固定の形で書く。書いた長さを返し、収まらなければ snprintf の要る長さ (cap 以上) を返す。
inline int format_fixed(char* buf, std::size_t cap, float x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, double(x));
}
inline int format_fixed(char* buf, std::size_t cap, double x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, x);
}
inline int format_fixed(char* buf, std::size_t cap, long double x, int k) {
 // to_chars の long double は処理系によって無いので、いつも %Lf に落とす。
 return std::snprintf(buf, cap, "%.*Lf", k, x);
}
// void write(std::string&) const を持つ型 (1 トークンの形を書く型)。
template <class T> constexpr bool has_token_write_v= requires(const T& x, std::string& s) { x.write(s); };
// out に << で書く void write(Out&) const を持つ型 (幾何の型)。Out は Printer か ostream。
template <class T, class Out> constexpr bool has_out_write_v= requires(const T& x, Out& out) { x.write(out); };
// 法を持つ整数の型 (ZMod など)。static mod() と、整数を返す val() を持つ。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); requires std::is_integral_v<decltype(x.val())>; };
// data() と size() を持つ並び (std::vector、std::array、std::span など)。文字列と、自分の write を持つ型は除く。
template <class T> constexpr bool is_sequence_v= !std::is_same_v<T, std::string> && !std::is_same_v<T, std::string_view> && !has_token_write_v<T> && !has_out_write_v<T, Printer> && requires(const T& x) { *x.data(); x.size(); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T> || std::is_same_v<T, __int128>;
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T>;
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 出力を書く道具。1 つの翻訳単位に 1 つ作り、out << x と out.print(...) で書く。
class Printer {
 public:
  Printer(): buf_(new char[CAP]) {}
  ~Printer() { flush(); }
  Printer(const Printer&)= delete;
  Printer& operator=(const Printer&)= delete;
  template <class T> Printer& operator<<(const T& x) {
   put(x);
   return *this;
  }
  // 文字列の定数と const char* は呼ぶ側に展開させる。定数は長さがコンパイル時に決まり、strlen の呼び出しが消える。
  [[gnu::always_inline]] Printer& operator<<(const char* s) {
   append(s, std::strlen(s));
   return *this;
  }
  // 空白で区切って並べ、最後に改行する。
  template <class T, class... Rest> void print(const T& a, const Rest&... rest) {
   put(a);
   ((put(' '), put(rest)), ...);
   put('\n');
  }
  // 並びの要素を、1 行に 1 つずつ書く。
  template <class T> void print_lines(const T& v) { put_each(v.data(), v.size(), '\n'); }
  // 溜めた分を fwrite して fflush する。対話の問題では、読む前に呼ぶ。
  void flush() {
   drain();
   std::fflush(stdout);
  }
  // 以後の浮動小数点数を、小数 k 桁の固定の形で書く (k が負なら 0 にする)。
  Printer& fixed(int k) {
   fixed_digits_= k > 0 ? k : 0;
   return *this;
  }
  // 以後の浮動小数点数を、読み直すと同じ値に戻る最短の形で書く (既定)。
  Printer& shortest() {
   fixed_digits_= -1;
   return *this;
  }
 protected:  // PrinterSimd が、溜める領域と 1 個ずつの書き方を使う
  static constexpr std::size_t CAP= std::size_t(1) << 16;
  std::unique_ptr<char[]> buf_;
  std::size_t len_= 0;
  std::string tmp_;        // write(std::string&) を持つ型は、ここに書いてから写す
  int fixed_digits_= -1;  // -1 なら最短の形、0 以上なら小数の桁数
  void drain() {
   if (len_) std::fwrite(buf_.get(), 1, len_, stdout), len_= 0;
  }
  // 続けて n 文字 (CAP 以下) を書ける所を返す。
  char* room(std::size_t n) {
   if (len_ + n > CAP) drain();
   return buf_.get() + len_;
  }
  void append(const char* s, std::size_t n) {
   if (n > CAP / 2) return drain(), void(std::fwrite(s, 1, n, stdout));
   std::memcpy(room(n), s, n), len_+= n;
  }
  template <class T> void put(const T& x) {
   using U= std::remove_cvref_t<T>;
   if constexpr (std::is_same_v<U, char>) {
    *room(1)= x, ++len_;
   } else if constexpr (std::is_same_v<U, char*> || std::is_same_v<U, const char*> || (std::is_array_v<U> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<U>>, char>)) {
    append(x, std::strlen(x));
   } else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
    append(x.data(), x.size());
   } else if constexpr (std::is_same_v<U, bool>) {
    put(x ? '1' : '0');
   } else if constexpr (printer_internal::is_int128_v<U> || std::is_integral_v<U>) {
    put_integer(x);
   } else if constexpr (std::is_floating_point_v<U>) {
    put_floating(x);
   } else if constexpr (printer_internal::is_modular_v<U>) {
    put_integer(x.val());
   } else if constexpr (printer_internal::has_token_write_v<U>) {
    tmp_.clear(), x.write(tmp_), append(tmp_.data(), tmp_.size());
   } else if constexpr (printer_internal::has_out_write_v<U, Printer>) {
    x.write(*this);
   } else if constexpr (printer_internal::is_sequence_v<U>) {
    put_each(x.data(), x.size(), ' '), len_-= x.size() > 0;  // 最後の空白は、いつも領域に残っている
   } else if constexpr (requires { std::tuple_size<U>::value; }) {
    std::apply([this](const auto&... e) { ((this->put(e), this->put(' ')), ...); }, x), len_-= std::tuple_size<U>::value > 0;
   } else {
    static_assert(printer_internal::always_false_v<U>, "Printer が書けない型");
   }
  }
  // a[0] から a[n - 1] を書き、どれのあとにも sep を書く。
  template <class T> void put_each(const T* a, std::size_t n, char sep) {
   for (std::size_t i= 0; i < n; ++i) put(a[i]), put(sep);
  }
  template <class T> void put_integer(T x) {
   if constexpr (sizeof(T) <= 8) {
    char* const p= room(24);
    if constexpr (printer_internal::is_signed_int_v<T>) len_+= std::size_t(printer_internal::put_int(p, static_cast<long long>(x)) - p);
    else len_+= std::size_t(printer_internal::put_u64(p, static_cast<unsigned long long>(x)) - p);
   }
#ifdef __SIZEOF_INT128__
   else {
    char *const p= room(40), *q= p;
    unsigned __int128 u= (unsigned __int128)x;
    if constexpr (printer_internal::is_signed_int_v<T>)
     if (x < 0) *q++= '-', u= 0 - u;
    len_+= std::size_t(printer_internal::put_u128(q, u) - p);
   }
#endif
  }
  template <class T> void put_floating(T x) {
   char tmp[64];
   if (fixed_digits_ >= 0) {
    const int n= printer_internal::format_fixed(tmp, sizeof tmp, x, fixed_digits_);
    if (n < int(sizeof tmp)) return append(tmp, std::size_t(n));
    // 大きい数に大きい桁数を指定すると 64 byte に収まらない。要る長さを測ってから書く。
    std::string big(std::size_t(n) + 1, '\0');
    printer_internal::format_fixed(big.data(), big.size(), x, fixed_digits_);
    return append(big.data(), std::size_t(n));
   }
   append(tmp, std::size_t(printer_internal::format_shortest(tmp, x)));
  }
};
#undef NEO_PRINTER_TO_CHARS

// 入力を速く読む道具。fd 0 から read(2) で来ている分だけを読み足す。
// 入力を最初に全部読む形ではないので、対話の問題でも、届いた分だけで読める。
// 長いトークンは領域を倍々に広げて受け、その領域を指す std::string_view として型の read に渡す (写さない)。
// 読める型は、符号つきと符号なしの整数 (64 bit までと __int128)、char (空白でない次の 1 文字)、std::string (トークン)、
// 浮動小数点数、static T read(std::string_view) を持つ型 (BigInt、ZMod、GF2p64 など)、
// in から >> で読む static T read(In&) を持つ型 (幾何の型)、法を持つ整数の型 (static mod() と val() を持つ型。ZMod など)、
// これらを並べた std::pair、std::tuple、std::array (前から順に読む) と、大きさを決めた std::vector と std::span。
// 型の側の read を先に見て、無いときだけ整数の決まりに落ちる。
// 法を持つ整数の型は、18 桁までのトークンなら整数で読んでから剰余にし、それより長ければ read があれば read で、無ければ桁ごとに法で畳んで読む (値は同じ)。
// 入力の終わりを過ぎて読もうとしたときと、整数か浮動小数点数のトークンが読めないときは、stderr に 1 行出して exit(1) する。
// 入力の終わりまで読む問題は while (!in.eof()) で回す。in >> n && n のような std::cin と同じ書き方もできる (真偽は常に真)。
// scanf や std::cin と混ぜてはいけない (Scanner は fd 0 から直接読むので、stdio のバッファと食い違う)。同じ fd に 2 つ以上の Scanner を作ってもいけない。
// read(2) の所だけ #ifdef で切り替える (Windows は _read)。Windows では確かめていない。
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
namespace scanner_internal {
#ifdef __SIZEOF_INT128__
using wide_unsigned= unsigned __int128;
#else
using wide_unsigned= unsigned long long;
#endif
// 空白は空白、\t、\n、\r。
constexpr bool is_white(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
// p から 8 文字がどれも数字なら、その 8 桁の値を w に置いて true を返す。little endian の機械だけで使い、ほかは 1 桁ずつ読む。
inline bool digits8(const char* p, unsigned long long& w) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long x;
 std::memcpy(&x, p, 8);
 x-= 0x3030303030303030ull;  // 数字なら、どのバイトも 0 から 9 になる
 if ((x | (x + 0x7676767676767676ull)) & 0x8080808080808080ull) return false;
 x= x * 10 + (x >> 8);  // 2 桁ずつ (下位の 8 bit に入る)
 x= ((x & 0x000000FF000000FFull) * (100 + (1000000ull << 32)) + ((x >> 16) & 0x000000FF000000FFull) * (1 + (10000ull << 32))) >> 32;
 w= x;
 return true;
#else
 (void)p, (void)w;
 return false;
#endif
}
[[noreturn]] inline void fail(const char* message) {
 std::fprintf(stderr, "Scanner: %s\n", message);
 std::exit(1);
}
// 読めなかったトークンの先頭を添えて落とす。長いトークンでも stderr を埋めないよう、先頭の 32 文字までにする。
[[noreturn]] inline void fail_token(const char* message, std::string_view token) {
 const std::size_t n= token.size() < 32 ? token.size() : 32;
 std::fprintf(stderr, "Scanner: %s (トークンの先頭: %.*s%s)\n", message, int(n), token.data(), n < token.size() ? "..." : "");
 std::exit(1);
}
template <class T> struct is_vector: std::false_type {};
template <class T> struct is_vector<std::vector<T>>: std::true_type {};
template <class T> constexpr bool is_vector_v= is_vector<T>::value;
// std::pair、std::tuple、std::array。
template <class T> constexpr bool is_tuple_v= requires { std::tuple_size<T>::value; };
template <class T> constexpr bool is_array_v= false;
template <class T, std::size_t N> constexpr bool is_array_v<std::array<T, N>> = true;
// 要素を順に読む並び。
template <class T> constexpr bool is_sequence_v= is_vector_v<T> || is_array_v<T>;
template <class T> constexpr bool is_sequence_v<std::span<T>> = true;
// static T read(std::string_view) を持つ型。
template <class T> constexpr bool has_read_v= requires(std::string_view s) { T::read(s); };
// in から >> で読む static T read(In&) を持つ型 (幾何の型)。In は Scanner か istream。
template <class T, class In> constexpr bool has_in_read_v= requires(In& in) { T::read(in); };
// 法を持つ整数の型 (ZMod など)。static mod() と val() を持ち、T(long long) で剰余になる。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); x.val(); T(0ll); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 入力を読む道具。1 つの翻訳単位に 1 つ作り、in >> x と in.read(...) で読む。
class Scanner {
 public:
  // fd は既定で 0 (標準入力)。buffer_size は最初の領域の大きさで、トークンが収まらなければ倍々に広げる。
  explicit Scanner(int fd= 0, std::size_t buffer_size= std::size_t(1) << 16)
      : fd_(fd), buf_(new char[buffer_size ? buffer_size : 1]), cap_(buffer_size ? buffer_size : 1) {}
  Scanner(const Scanner&)= delete;
  Scanner& operator=(const Scanner&)= delete;
  // in.read() の戻り値。int n = in.read(); のように、そのまま T として受ける。
  // 変換は && 付きなので、auto x = in.read(); と受けた x を使うと組めない (読み漏れを防ぐ)。
  struct Reader {
   Scanner& in;
   template <class T> operator T() && { return in.read_one<T>(); }
  };
  Reader read() { return Reader{*this}; }
  // 左から順に読んで tuple で返す。auto [a, b] = in.read<int, long long>(); は a、b の順に読む。
  template <class T, class... Rest> std::tuple<T, Rest...> read() { return std::tuple<T, Rest...>{read_one<T>(), read_one<Rest>()...}; }
  template <class T> std::vector<T> read_vec(int n) {
   std::vector<T> v(n);
   for (auto& e : v) read_into(e);
   return v;
  }
  // 左から順に読む。std::vector を渡すと、大きさを決めた分だけ要素を順に読む。
  template <class T> Scanner& operator>>(T& x) {
   read_into(x);
   return *this;
  }
  // 並びの一部だけを読む。a[1] から読むなら in >> std::span(a).subspan(1)。
  template <class T> Scanner& operator>>(std::span<T> x) {
   read_into(x);
   return *this;
  }
  // std::cin と同じ書き方 (for (int n; in >> n && n;) など) のための真偽。Scanner は読めないときに exit するので、
  // 真偽を見る時点では常に真になる。入力の終わりで止める読み方には eof() を使う。
  explicit operator bool() const noexcept { return true; }
  // 空白を読み飛ばし、入力が残っていなければ true を返す。ファイルの終わりまで読む問題で while (!in.eof()) と使う。
  bool eof() { return !skip_white(); }
 protected:  // ScannerSimd が、読んだ分の領域と 1 個ずつの読み方を使う
  template <class T> void read_into(T& x) {
   if constexpr (scanner_internal::is_sequence_v<T>) {
    for (auto& e : x) read_into(e);
   } else if constexpr (scanner_internal::is_tuple_v<T>) std::apply([this](auto&... e) { (this->read_into(e), ...); }, x);
   else x= read_one<T>();
  }
  template <class T> T read_one() {
   if constexpr (scanner_internal::is_tuple_v<T>) {
    T x;
    read_into(x);
    return x;
   } else if constexpr (scanner_internal::is_modular_v<T>) return read_modular<T>();
   else if constexpr (scanner_internal::has_read_v<T>) return T::read(next_token());
   else if constexpr (scanner_internal::has_in_read_v<T, Scanner>) return T::read(*this);
   else if constexpr (std::is_same_v<T, char>) return read_char();
   else if constexpr (std::is_same_v<T, std::string>) return std::string(next_token());
   else if constexpr (std::is_same_v<T, bool>) return read_integer<unsigned>() != 0;
   else if constexpr (scanner_internal::is_int128_v<T> || std::is_integral_v<T>) return read_integer<T>();
   else if constexpr (std::is_floating_point_v<T>) return read_floating<T>();
   else static_assert(scanner_internal::always_false_v<T>, "Scanner が読めない型");
  }
  int fd_;
  std::unique_ptr<char[]> buf_;
  std::size_t cap_= 0, pos_= 0, len_= 0;
  bool eof_= false;
  // 領域の後ろに、来ている分だけを読み足す。読めたら true、入力の終わりか読みのエラーなら false。
  bool fill() {
   if (eof_) return false;
   if (len_ == cap_) grow();
   std::ptrdiff_t got;
   do {
#ifdef _WIN32
    got= ::_read(fd_, buf_.get() + len_, unsigned(cap_ - len_));
#else
    got= ::read(fd_, buf_.get() + len_, cap_ - len_);
#endif
   } while (got < 0 && errno == EINTR);
   if (got <= 0) {
    eof_= true;
    return false;
   }
   len_+= std::size_t(got);
   return true;
  }
  void grow() {
   const std::size_t ncap= cap_ ? cap_ * 2 : 1;
   std::unique_ptr<char[]> nb(new char[ncap]);
   if (len_) std::memcpy(nb.get(), buf_.get(), len_);
   buf_= std::move(nb);
   cap_= ncap;
  }
  // 空白を飛ばして次のトークンの先頭に pos_ を合わせる。入力の終わりなら false。
  // 読んだ分を使い切ったら、先頭から読み直す。
  bool skip_white() {
   for (;;) {
    while (pos_ < len_ && scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) return true;
    pos_= len_= 0;
    if (!fill()) return false;
   }
  }
  // 次のトークン。領域を指す view を返すので、次の読みの前に使い切ること。
  // トークンが読んだ分の終わりにかかったら、読み終えた前の部分を捨ててトークンを先頭に詰めてから読み足す。
  // 詰めないと、領域がいっぱいのときに前の部分ごと倍に広げるので、領域が入力の長さまで育つ。
  // 詰めたあとも領域がいっぱいなら、トークンが領域より長いので、fill が倍に広げる。
  // 返す view はトークンを読み終えてから作るので、指し先は動かない。
  std::string_view next_token() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   std::size_t start= pos_;
   for (;;) {
    while (pos_ < len_ && !scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) break;
    if (start > 0) {
     std::memmove(buf_.get(), buf_.get() + start, len_ - start);
     pos_-= start, len_-= start, start= 0;
    }
    if (!fill()) break;
   }
   return std::string_view(buf_.get() + start, pos_ - start);
  }
  char read_char() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   return buf_[pos_++];
  }
  // 次のトークンが読んだ分の中で終わっていれば、符号と 10 進の桁を、切り出さずに直に読む (8 桁ずつまとめて足す)。
  // トークンが読んだ分の終わりにかかるときと、桁が most を超えるときは、何も進めずに false を返すので、切り出してから読む。
  template <class W> [[gnu::always_inline]] bool read_digits(W& v, bool& minus, std::ptrdiff_t most) {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   const char *p= buf_.get() + pos_, *const e= buf_.get() + len_;
   minus= *p == '-';
   p+= minus || *p == '+';
   const char* const first= p;
   v= 0;
   for (unsigned long long w; p + 8 <= e && scanner_internal::digits8(p, w); p+= 8) v= v * 100000000 + W(w);
   while (p < e && unsigned(*p - '0') < 10) v= v * 10 + W(*p++ - '0');
   if (p == first || p - first > most) return false;
   while (p < e && !scanner_internal::is_white(*p)) ++p;  // 数字のあとに続く文字は、トークンの残りとして読み捨てる
   if (p == e) return false;
   pos_= std::size_t(p - buf_.get());
   return true;
  }
  // 符号と 10 進の桁を読む。型の幅を超えた分は 2^64 (128 bit の型なら 2^128) で切り捨てる。
  template <class T> T read_integer() {
   using U= std::make_unsigned_t<T>;
   std::conditional_t<(sizeof(T) <= 8), unsigned long long, scanner_internal::wide_unsigned> w;
   bool minus;
   if (read_digits(w, minus, PTRDIFF_MAX)) return T(minus ? U(0) - U(w) : U(w));
   const std::string_view s= next_token();
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   scanner_internal::wide_unsigned v= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) v= v * 10 + scanner_internal::wide_unsigned(s[i] - '0');
   return T(neg ? U(0) - U(v) : U(v));
  }
  template <class T> T read_floating() {
   const std::string_view s= next_token();
   char small[64];
   std::string big;
   const char* p;
   if (s.size() < sizeof small) {
    std::memcpy(small, s.data(), s.size());
    small[s.size()]= '\0';
    p= small;
   } else {
    big.assign(s.data(), s.size());
    p= big.c_str();
   }
   char* end;
   T v;
   if constexpr (std::is_same_v<T, float>) v= std::strtof(p, &end);
   else if constexpr (std::is_same_v<T, double>) v= std::strtod(p, &end);
   else v= std::strtold(p, &end);
   if (end == p) scanner_internal::fail_token("浮動小数点数のトークンが読めなかった。問題の入力の形を確かめる", s);
   return v;
  }
  // 法を持つ整数の型。18 桁までは整数で読んでから剰余にし、長いトークンは桁ごとに法で畳む (10 万桁の数もそのまま読める)。
  template <class T> T read_modular() {
   unsigned long long v;
   bool minus;
   if (read_digits(v, minus, 18)) return T(minus ? -(long long)v : (long long)v);
   const std::string_view s= next_token();
   if constexpr (scanner_internal::has_read_v<T>) return T::read(s);
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   const unsigned long long m= (unsigned long long)T::mod();
   unsigned long long r= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) r= (r * 10 + (unsigned long long)(s[i] - '0')) % m;
   return neg && r ? T(-(long long)r) : T((long long)r);
  }
};

int main() {
  Scanner in;
  Printer out;
  int t;
  in >> t;
  for (int ti = 0; ti < t; ++ti) {
    int n, m;
    in >> n >> m;
    std::vector<std::array<int, 2>> es(m);
    for (int i = 0; i < m; ++i) {
      int a, b;
      in >> a >> b;
      es[i] = {a - 1, b - 1};
    }
    const auto c = find_odd_cycle(n, es);
    if (!c) {
      out << -1 << '\n';
      continue;
    }
    const int k = int(c->vertex.size());
    out << k << '\n';
    for (int i = 0; i < k; ++i) {
      if (i) out << ' ';
      out << c->vertex[i] + 1;
    }
    out << '\n';
  }
}
