#pragma once
// 参照実装 (手書き)。長さ優先の分解の ladder と、道の頭だけに持つ 2 の冪の飛び先の表で、k 個上の祖先を O(1) で答える。
// 頭までの距離 d 以下なら ladder を 1 回引き、そうでなければ頭の 2^j 個上 (j = floor(log2(k - d))) へ飛んで残りを ladder で引く。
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
    lp.head_table(tab, toff);
  }

  int la(int v, int k) const {
    if (!k) return v;
    const int d = lp.vth[std::size_t(v)];
    if (k <= d) return lp.ladder[std::size_t(lp.lpos[std::size_t(v)] - k)];
    const int k1 = k - d, j = p5903::floor_log2(unsigned(k1));
    return lp.ladder[std::size_t(tab[std::size_t(toff[std::size_t(v)] + j)] - (k1 - (1 << j)))];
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
