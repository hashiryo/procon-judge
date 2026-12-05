#pragma once
// 葉 (道の終わり) だけに 2 の冪の飛び先の表を持つ ladder で、k 個上の祖先を O(1) で答える。
// v の道の終わり b から K = k + (v の高さ) 個上を、2^j 個上の飛びと ladder で引く。
#include <cstddef>
#include <vector>
#include "common.hpp"

struct Solver {
  int n, q;
  unsigned int s0;
  p5903::LongPath lp;
  std::vector<int> tab, toff;

  Solver(int n_, const std::vector<int>& par, int q_, unsigned int s) : n(n_), q(q_), s0(s) {
    lp.build(par);
    lp.leaf_table(tab, toff);
  }

  int la(int v, int k) const {
    if (!k) return v;
    const int K = k + lp.hgt[std::size_t(v)], j = p5903::floor_log2(unsigned(K));
    return lp.ladder[std::size_t(tab[std::size_t(toff[std::size_t(v)] + j)] - (K - (1 << j)))];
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
