#pragma once
// グラフの土台の試作 (2 回目)。辺の並びをテンプレートで受け、写さない。辺の要素は、構造化束縛で 2 つの端点に分けられる型
// (std::array<int, 2>、std::pair<int, int>、メンバが 2 つの struct) なら何でもよい。辺を持つ型は、入力を読むときの入れ物に
// とどめる (EdgeList)。1 回目の試作 (graph.hpp) は辺の列の型 Graph を受けたが、2 回目は辺の並びを直接受ける。
// 設計の方向は algo-notes の notes/neo-library-graph.md。名前と置き場所は仮で、NeoLibrary にはまだ置かない。
#include <array>
#include <cstddef>
#include <cstring>
#include <vector>
namespace graph2 {
// 隣接を作る向き。both は無向 (両端から)、forward は u から v へ、backward は v から u へ。
enum class Dir { both, forward, backward };
// 数え上げのソートで CSR を組む。es の要素 e は構造化束縛で [u, v] に分けられる型。
// start に n + 1 個、dat に (both なら 2 m、ほかは m) 個を書く。頂点 x の隣接は start[x] 以上 start[x + 1] 未満で、
// val(i, from, to) が dat に置く値 (頂点の CSR なら to、辺の番号の CSR なら i)。
// 辺を後ろから置くので、どの頂点の隣接も辺の番号の昇順になる。
template <Dir D, class T, class Es, class Val>
void build_csr(int n, const Es& es, Val val, int* start, T* dat) {
 std::memset(start, 0, std::size_t(n + 1) * sizeof(int));
 for(const auto& e: es) {
  const auto& [u, v]= e;
  if constexpr(D != Dir::backward) ++start[u];
  if constexpr(D != Dir::forward) ++start[v];
 }
 for(int x= 0; x < n; ++x) start[x + 1]+= start[x];
 for(std::size_t i= es.size(); i--;) {
  const auto& [u, v]= es[i];
  if constexpr(D != Dir::backward) dat[--start[u]]= val(i, u, v);
  if constexpr(D != Dir::forward) dat[--start[v]]= val(i, v, u);
 }
}
// 上の CSR を vector で持つ型。start の要素は n + 1 個。
template <class T> struct CSR {
 std::vector<int> start;
 std::vector<T> dat;
 int size() const { return (int)start.size() - 1; }
};
// 辺の並びから CSR を組んで vector で返す。
template <Dir D, class T, class Es, class Val>
CSR<T> build_csr(int n, const Es& es, Val val) {
 CSR<T> r;
 r.start.resize(n + 1);
 r.dat.resize(std::size_t(D == Dir::both ? 2 : 1) * es.size());
 build_csr<D, T>(n, es, val, r.start.data(), r.dat.data());
 return r;
}
// 辺の番号で引く重み w を、辺の番号の CSR の並びに写した配列を作る。隣接をなめながら重みも読めるようにする。
template <class T>
std::vector<T> csr_weights(const CSR<int>& ids, const std::vector<T>& w) {
 std::vector<T> r(ids.dat.size());
 for(std::size_t k= 0; k < r.size(); ++k) r[k]= w[ids.dat[k]];
 return r;
}
// (相手の頂点, 辺の番号)。(相手, 辺の番号) の CSR の要素。
struct OrientedEdge {
 int to, id;
};
// 辺を持つ型。入力を読むときの入れ物で、アルゴリズムには渡さない (アルゴリズムは辺の並び (es) を直接受ける)。
// 1 始まりの入力を 0 始まりに直す口 (-- を付けるか) は仮。
struct EdgeList {
 int n= 0;
 std::vector<std::array<int, 2>> es;
 EdgeList()= default;
 explicit EdgeList(int n): n(n) {}
 EdgeList(int n, std::size_t m): n(n), es(m) {}
 int vertex_size() const { return n; }
 int edge_size() const { return (int)es.size(); }
 int add_edge(int u, int v) {
  es.push_back({u, v});
  return (int)es.size() - 1;
 }
 std::array<int, 2>& operator[](int i) { return es[i]; }
 const std::array<int, 2>& operator[](int i) const { return es[i]; }
 EdgeList& operator--() {
  for(auto& e: es) --e[0], --e[1];
  return *this;
 }
};
}
