#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/maximal_cliques.hpp"

// NeoLibrary の enumerate_maximal_cliques で、極大クリークをすべて集める。out は void を返すので、
// 全部を列挙する。クリークの中の頂点の順は探索で選んだ順 (番号の昇順ではない)。
inline std::vector<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es) {
  std::vector<std::vector<int>> res;
  enumerate_maximal_cliques(n, es, [&](const std::vector<int> &c) { res.push_back(c); });
  return res;
}
