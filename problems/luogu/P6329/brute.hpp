#pragma once
// 愚直解 (pj testdata crosscheck 用)。問いのたびに x から幅優先して距離を出し、k 以内の値の和を取る。
// 復号も行う。小さい入力だけを想定する。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::vector<int>> g;
  std::vector<long long> val;
  Solver(int n_, const std::vector<long long>& values, const std::vector<std::array<int, 2>>& es)
      : n(n_), g(std::size_t(n_)), val(values) {
    for (const auto& e : es) g[e[0]].push_back(e[1]), g[e[1]].push_back(e[0]);
  }
  std::vector<long long> run(const std::vector<std::array<long long, 3>>& ops) {
    std::vector<long long> ans, d(std::size_t(n), 0);
    std::vector<int> q;
    ans.reserve(ops.size()), q.reserve(std::size_t(n));
    long long last = 0;
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int x = int((e[1] ^ last) - 1);
        const long long k = e[2] ^ last;
        std::fill(d.begin(), d.end(), -1);
        q.clear(), d[x] = 0, q.push_back(x);
        long long s = 0;
        for (std::size_t i = 0; i < q.size(); ++i) {
          const int v = q[i];
          if (d[v] <= k) s += val[v];
          for (const int u : g[v])
            if (d[u] < 0) d[u] = d[v] + 1, q.push_back(u);
        }
        ans.push_back(s), last = s;
      } else {
        const int x = int((e[1] ^ last) - 1);
        val[x] = e[2] ^ last;
      }
    }
    return ans;
  }
};
