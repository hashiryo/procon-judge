#pragma once
// NeoLibrary の sliding_window_extrema (neo/base/ds/range/sliding_window_extrema.hpp、sirkit の写し) を使う。同じ問題の写し
// sirkit.hpp と、ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <vector>
#include "neo/base/ds/range/sliding_window_extrema.hpp"
// 前処理も計測区間に入るよう、窓の最小値はすべて run で求める。
struct Solver {
  int l;
  const std::vector<long long> &a;
  std::vector<long long> ans;
  Solver(int l_, const std::vector<long long> &a_) : l(l_), a(a_) {}
  void run() {
    const auto m = sliding_window_extrema(a, (std::size_t)l);
    ans.assign(m.begin(), m.end());
  }
  const std::vector<long long> &answer() const { return ans; }
};
