#pragma once
// 愚直解 (pj testdata crosscheck 用)。問いごとに親を k 回たどる。小さい入力 (gen.py の seed 1000 以上) でだけ使う。
#include <cstddef>
#include <vector>
#include "common.hpp"

struct Solver {
  int n, q;
  unsigned int s0;
  std::vector<int> par, dep;

  Solver(int n_, const std::vector<int>& par_, int q_, unsigned int s) : n(n_), q(q_), s0(s), par(par_) {
    dep.assign(std::size_t(n), 0);
    for (int v = 0; v < n; ++v)
      for (int x = v; par[x] >= 0; x = par[x]) ++dep[std::size_t(v)];
  }

  unsigned long long run() {
    unsigned int state = s0, ans = 0;
    unsigned long long xo = 0;
    for (int i = 1; i <= q; ++i) {
      const unsigned int x = (p5903::next_rand(state) ^ ans) % unsigned(n);
      const unsigned int k = (p5903::next_rand(state) ^ ans) % unsigned(dep[std::size_t(x)] + 1);
      int v = int(x);
      for (unsigned int c = 0; c < k; ++c) v = par[std::size_t(v)];
      ans = unsigned(v) + 1;
      xo ^= (unsigned long long)i * ans;
    }
    return xo;
  }
};
