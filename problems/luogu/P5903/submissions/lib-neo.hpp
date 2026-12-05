#pragma once
// 骨格 Tree の la (道を上がる O(log N)) で k 個上の祖先を答える。
#include <cstddef>
#include <vector>
#include "common.hpp"
#include "neo/base/ds/tree/Tree.hpp"

struct Solver {
  int n, q;
  unsigned int s0;
  Tree tree;

  Solver(int n_, const std::vector<int>& par, int q_, unsigned int s) : n(n_), q(q_), s0(s), tree(par) {}

  unsigned long long run() {
    unsigned int state = s0, ans = 0;
    unsigned long long xo = 0;
    for (int i = 1; i <= q; ++i) {
      const unsigned int x = (p5903::next_rand(state) ^ ans) % unsigned(n);
      const unsigned int k = (p5903::next_rand(state) ^ ans) % unsigned(tree.depth(int(x)) + 1);
      ans = unsigned(tree.la(int(x), int(k))) + 1;
      xo ^= (unsigned long long)i * ans;
    }
    return xo;
  }
};
