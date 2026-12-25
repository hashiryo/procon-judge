#pragma once
// NeoLibrary の PermutationGroup (neo/algo/compute/group/PermutationGroup.hpp、sirkit の写し) を使う。同じ問題の写し
// yosupo_420512.hpp と、ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <vector>
#include "neo/algo/compute/group/PermutationGroup.hpp"
struct Solver {
  int n;
  std::vector<PermutationGroup::Permutation> gens;
  unsigned ans = 0;
  Solver(int n_, const std::vector<std::vector<int>> &g) : n(n_), gens(g.begin(), g.end()) {}
  void run() {
    const PermutationGroup group(n, gens);
    ans = (unsigned)group.order_mod(998244353);
  }
  unsigned answer() const { return ans; }
};
