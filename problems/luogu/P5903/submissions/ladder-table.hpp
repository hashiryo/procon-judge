#pragma once
// 頂点ごとの 2 の冪の飛び先の表 (n * log n) と ladder で、k 個上の祖先を O(1) で答える。
// j = floor(log2(k)) で 2^j 個上へ飛び、残り (< 2^j) を ladder で引く。
#include <cstddef>
#include <vector>
#include "common.hpp"

struct Solver {
  int n, q;
  unsigned int s0;
  p5903::LongPath lp;
  std::vector<int> up;
  int LOG = 1;

  Solver(int n_, const std::vector<int>& par, int q_, unsigned int s) : n(n_), q(q_), s0(s) {
    lp.build(par);
    lp.full_table(up, LOG);
  }

  int la(int v, int k) const {
    if (!k) return v;
    const int j = p5903::floor_log2(unsigned(k));
    const int u = up[std::size_t(v) * std::size_t(LOG) + std::size_t(j)];
    return lp.ladder[std::size_t(lp.lpos[std::size_t(u)] - (k - (1 << j)))];
  }

  unsigned long long run() {
    unsigned int state = s0, ans = 0;
    unsigned long long xo = 0;
    for (int i = 1; i <= q; ++i) {
      const unsigned int x = (p5903::next_rand(state) ^ ans) % unsigned(n);
      const unsigned int k = (p5903::next_rand(state) ^ ans) % unsigned(lp.dep[std::size_t(x)] + 1);
      ans = unsigned(la(int(x), int(k))) + 1;
      xo ^= (unsigned long long)i * ans;
    }
    return xo;
  }
};
