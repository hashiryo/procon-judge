#pragma once
// NeoLibrary の for_each_triangle (neo/algo/count/graph/triangles.hpp)。この問題で書き比べた bitset_hybrid の提出と
// 同じ中身 (行き先の多い頂点の bitset、共通部分の popcount、拾うか短い方の列を走査するかの選択) で、前処理 (次数の
// 順位、CSR、bitset) を関数の中で行うため、計測区間の中に入る。値の和は f の中で、三角形ごとの x_a x_b x_c を
// 128 bit に足し、最後に 1 回だけ 998244353 の剰余を取る (三角形の数は 10^7 ほどまでなので、途中で溢れない)。
// 内側のループで変わるのは b だけなので、x_a x_c を先に掛ける (ループの外に出る)。
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/algo/count/graph/triangles.hpp"
struct Solver {
  static constexpr long long mod = 998244353;

  int n;
  std::vector<int> x;
  std::vector<std::array<int, 2>> es;
  long long ans = 0;

  Solver(int n_, std::vector<int> x_, std::vector<int> u, std::vector<int> v)
      : n(n_), x(std::move(x_)), es(u.size()) {
    for (std::size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }

  void run() {
    __int128 acc = 0;
    for_each_triangle(n, es, [&](int a, int b, int c) { acc += (__int128)((long long)x[a] * x[c]) * x[b]; });
    ans = (long long)(acc % mod);
  }

  long long answer() const { return ans; }
};
