#pragma once
// 愚直解 (pj testdata crosscheck 用)。問いのたびに v から幅優先し、最初に見つかった赤い頂点までの距離を出す。
// 小さい入力だけを想定する。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::vector<int>> g;
  std::vector<char> red;
  Solver(int n_, const std::vector<std::array<int, 2>>& es): n(n_), g(std::size_t(n_)) {
    for (const auto& e : es) g[e[0]].push_back(e[1]), g[e[1]].push_back(e[0]);
  }
  std::vector<int> run(const std::vector<std::array<int, 2>>& ops) {
    red.assign(std::size_t(n), 0), red[0] = 1;
    std::vector<int> ans, d(std::size_t(n), 0), q;
    ans.reserve(ops.size()), q.reserve(std::size_t(n));
    for (const auto& e : ops) {
      if (e[0] == 0) {
        red[e[1]] = 1;
        continue;
      }
      std::fill(d.begin(), d.end(), -1);
      q.clear(), d[e[1]] = 0, q.push_back(e[1]);
      int res = 0;
      for (std::size_t i = 0; i < q.size(); ++i) {
        const int v = q[i];
        if (red[v]) {
          res = d[v];
          break;
        }
        for (const int u : g[v])
          if (d[u] < 0) d[u] = d[v] + 1, q.push_back(u);
      }
      ans.push_back(res);
    }
    return ans;
  }
};
