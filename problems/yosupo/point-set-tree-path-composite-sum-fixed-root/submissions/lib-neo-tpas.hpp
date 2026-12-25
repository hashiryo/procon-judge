#pragma once
// NeoLibrary の TreePathAffineSum (neo/algo/compute/tree/TreePathAffineSum.hpp、sirkit の写し) を使う。根は頂点 0 なので、
// 答えは all_prod()。木の構築は、ほかの提出 (lib-neo.hpp、lib-neo-stt.hpp) と同じく計測区間の外に置く。
#include <array>
#include <optional>
#include <vector>
#include "neo/algo/compute/tree/TreePathAffineSum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
struct Solver {
  using Z = ZMod<998244353>;
  using Tree = TreePathAffineSum<Z>;
  std::optional<Tree> tree;
  const std::vector<std::array<u32, 4>> &qs;
  std::vector<u32> ans;

  Solver(int n, const std::vector<u32> &a, const std::vector<std::array<int, 2>> &edges, const std::vector<u32> &b,
         const std::vector<u32> &c, const std::vector<std::array<u32, 4>> &queries)
      : qs(queries) {
    std::vector<Z> values(n);
    for (int i = 0; i < n; ++i) values[i] = Z(a[i]);
    std::vector<Tree::Edge> es(n - 1);
    for (int i = 0; i + 1 < n; ++i) {
      const typename Tree::Affine f{Z(b[i]), Z(c[i])};
      es[i] = {edges[i][0], edges[i][1], f, f};
    }
    tree.emplace(values, es);
  }

  void run() {
    ans.resize(qs.size());
    for (std::size_t i = 0; i < qs.size(); ++i) {
      const auto &q = qs[i];
      if (q[0] == 0) tree->set_vertex((int)q[1], Z(q[2]));
      else tree->set_edge((int)q[1], {Z(q[2]), Z(q[3])});
      ans[i] = tree->all_prod().val();
    }
  }

  const std::vector<u32> &answers() const { return ans; }
};
