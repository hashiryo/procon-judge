#pragma once
// グラフの土台の試作。辺の列の型 (Edge, Graph) と、CSR を組む部品 (build_csr) と、重みを CSR の並びに写す道具
// (csr_weights)。名前と置き場所は仮で、NeoLibrary にはまだ置かない。設計の方向は algo-notes の
// notes/neo-library-graph.md。
// 今の Library の Graph.hpp の _ADJ マクロは使わず、CSR の組み立てをテンプレート (build_csr) にする。置き方は
// 今の Library と同じで、辺を後ろから置いて辺の番号の昇順を保つ (BipartiteMatching と two_sat が順に頼っている)。
#include <cstddef>
#include <cstring>
#include <vector>
namespace graph {
// 辺。両端の u, v を持ち、相手の端点を返す。to(u) が v、to(v) が u になる (向きは使う側が決める)。
struct Edge {
 int u, v;
 int from() const { return u; }
 int to(int x) const { return u ^ v ^ x; }
};
// 辺の列。頂点の数と辺を持つ。
struct Graph {
 int n= 0;
 std::vector<Edge> es;
 Graph()= default;
 explicit Graph(int n): n(n) {}
 Graph(int n, std::size_t m): n(n), es(m) {}
 int vertex_size() const { return n; }
 int edge_size() const { return (int)es.size(); }
 int add_edge(int u, int v) {
  es.push_back({u, v});
  return (int)es.size() - 1;
 }
 Edge& operator[](int i) { return es[i]; }
 const Edge& operator[](int i) const { return es[i]; }
};
// 隣接を作る向き。both は無向 (両端から)、forward は u から v へ、backward は v から u へ。
enum class Dir { both, forward, backward };
// 数え上げのソートで CSR を組む。start に n + 1 個、dat に (2 なら m の 2 倍、ほかは m) 個を書く。
// start は n + 1 個の区切りで、頂点 x の隣接は start[x] 以上 start[x + 1] 未満。val(i, from, to) が dat に置く値で、
// 頂点の CSR なら to、辺の番号の CSR なら i、(行き先, 辺の番号) の CSR ならその組を返す。
// 辺を後ろから置くので、どの頂点の隣接も辺の番号の昇順になる。
template <Dir D, class T, class Es, class Val>
void build_csr(int n, const Es& es, Val val, int* start, T* dat) {
 std::memset(start, 0, std::size_t(n + 1) * sizeof(int));
 for(const Edge& e: es) {
  if constexpr(D != Dir::backward) ++start[e.u];
  if constexpr(D != Dir::forward) ++start[e.v];
 }
 for(int x= 0; x < n; ++x) start[x + 1]+= start[x];
 for(std::size_t i= es.size(); i--;) {
  const Edge& e= es[i];
  if constexpr(D != Dir::backward) dat[--start[e.u]]= val(i, e.u, e.v);
  if constexpr(D != Dir::forward) dat[--start[e.v]]= val(i, e.v, e.u);
 }
}
// 上の CSR を vector で持つ型。start の要素は n + 1 個。
template <class T> struct CSR {
 std::vector<int> start;
 std::vector<T> dat;
 int size() const { return (int)start.size() - 1; }
};
// 辺の列から CSR を組んで vector で返す。
template <Dir D, class T, class Val>
CSR<T> build_csr(int n, const Graph& g, Val val) {
 CSR<T> r;
 r.start.resize(n + 1);
 r.dat.resize(std::size_t(D == Dir::both ? 2 : 1) * g.es.size());
 build_csr<D, T>(n, g.es, val, r.start.data(), r.dat.data());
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
// 強連結成分分解の結果 (試作)。comp[v] は頂点 v の成分の番号で、成分を縮めた DAG のトポロジカル順。
struct SccResult {
 int count;
 std::vector<int> comp;
};
}
