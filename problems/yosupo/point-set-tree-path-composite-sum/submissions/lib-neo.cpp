// Library Checker の tree/point_set_tree_path_composite_sum を NeoLibrary の TopTree だけで解く。
// 各頂点の値は (a, b, sx, sy) で、x -> a x + b (この頂点を通るときの 1 次変換) と、和の側 (sx, sy)。
// op は道の順の合成 (積は a, b、和は前の変換を掛けて足す)、rake は同じ頂点にぶら下がる部分の和だけを足す。
// 辺の関数は頂点にできないので、木を分割して元の頂点 n 個と辺の頂点 n-1 個を交互に並べる。頂点の値は
// (1, 0, A[v], 1)、辺の値は (B, C, 0, 0)。R を根とした全体の積の和の側が Σ_v P(R, v) になる。
#include <array>
#include <vector>
#include "_shared/dyntree/io.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/tree/TopTree.hpp"

using mint = ZMod<998244353>;

struct PathSumAffine {
  using T = std::array<mint, 4>;  // a, b, sx, sy
  using E = char;
  static T ti() { return {mint(1), mint(0), mint(0), mint(0)}; }
  static T op(const T &x, const T &y) {
    return {x[0] * y[0], x[0] * y[1] + x[1], x[0] * y[2] + x[1] * y[3] + x[2], x[3] + y[3]};
  }
  static T rake(const T &x, const T &y) { return {mint(1), mint(0), x[2] + y[2], x[3] + y[3]}; }
  static T vertex(unsigned a) { return {mint(1), mint(0), mint(a), mint(1)}; }
  static T edge(unsigned b, unsigned c) { return {mint(b), mint(c), mint(0), mint(0)}; }
};

int main() {
  FastIn in;
  FastOut out;
  int n = in.read_int(), q = in.read_int();
  int m = 2 * n - 1;
  std::vector<PathSumAffine::T> a(m);
  for (int i = 0; i < n; ++i) a[i] = PathSumAffine::vertex(in.read_u32());
  std::vector<int> eu(n - 1), ev(n - 1);
  for (int i = 0; i + 1 < n; ++i) {
    eu[i] = in.read_int(), ev[i] = in.read_int();
    // 引数の中で read を 2 回呼ぶと、g++ は右から評価するので (b, c) が入れ替わる。
    unsigned b = in.read_u32(), c = in.read_u32();
    a[n + i] = PathSumAffine::edge(b, c);
  }
  TopTree<PathSumAffine> tt(a);
  for (int i = 0; i + 1 < n; ++i) tt.link(n + i, eu[i]), tt.link(n + i, ev[i]);
  for (int i = 0; i < q; ++i) {
    int t = in.read_int();
    if (t == 0) {
      int v = in.read_int();
      tt.set(v, PathSumAffine::vertex(in.read_u32()));
    } else {
      int e = in.read_int();
      unsigned b = in.read_u32(), c = in.read_u32();
      tt.set(n + e, PathSumAffine::edge(b, c));
    }
    int r = in.read_int();
    out.write_u64(tt.prod_all(r)[2].val());
    out.nl();
  }
}
