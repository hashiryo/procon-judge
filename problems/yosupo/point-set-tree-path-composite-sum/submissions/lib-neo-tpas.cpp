// NeoLibrary の TreePathAffineSum (neo/algo/compute/tree/TreePathAffineSum.hpp、sirkit の写し) を使う。入出力は NeoLibrary の
// Scanner と Printer。同じ問題の写し yosupo_425805.cpp と、値の型 (ZMod) と入出力のほかは同じ中身。
#include <vector>
#include "neo/algo/compute/tree/TreePathAffineSum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using Z = ZMod<998244353>;
int main() {
  Scanner in;
  Printer out;
  int n, q;
  in >> n >> q;
  std::vector<Z> values(n);
  for (auto &v : values) {
    unsigned x;
    in >> x;
    v = Z(x);
  }
  using Tree = TreePathAffineSum<Z>;
  std::vector<Tree::Edge> edges(n - 1);
  for (auto &e : edges) {
    unsigned b, c;
    in >> e.u >> e.v >> b >> c;
    e.toward_u = e.toward_v = {Z(b), Z(c)};
  }
  Tree tree(values, edges);
  for (int i = 0; i < q; ++i) {
    int kind, idx, r;
    unsigned x;
    in >> kind >> idx >> x;
    if (kind == 0) tree.set_vertex(idx, Z(x));
    else {
      unsigned y;
      in >> y;
      tree.set_edge(idx, {Z(x), Z(y)});
    }
    in >> r;
    out << tree.sum_from(r) << '\n';
  }
}
