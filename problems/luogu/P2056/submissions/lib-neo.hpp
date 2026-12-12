#pragma once
// NeoLibrary の DynamicTreeFarthestPair で解く。最初は全部の部屋の明かりが消えているので、構築子で
// 全頂点を有効にする。切り替えのたびに有効・無効を入れ替え、G では farthest を返す。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/DynamicTreeFarthestPair.hpp"

struct Solver {
  int n;
  std::vector<char> act;  // 明かりが消えている (有効な) 頂点
  DynamicTreeFarthestPair<int> fp;
  static std::vector<std::array<int, 3>> weighted(const std::vector<std::array<int, 2>>& es) {
    std::vector<std::array<int, 3>> r;
    r.reserve(es.size());
    for (const auto& e : es) r.push_back({e[0], e[1], 1});
    return r;
  }
  Solver(int n_, const std::vector<std::array<int, 2>>& es)
      : n(n_), act(std::size_t(n_), 1), fp(n_, weighted(es)) {
    for (int v = 0; v < n; ++v) fp.set_active(v, true);
  }
  std::vector<long long> run(const std::vector<std::array<int, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int v = int(e[1]);
        act[v] ^= 1, fp.set_active(v, act[v] != 0);
      } else {
        ans.push_back(fp.farthest());
      }
    }
    return ans;
  }
};
