#pragma once
// 愚直解 (pj testdata crosscheck 用)。通知のたびに道 k の重みを書き換え、全部の道で Kruskal をやり直す。
// 小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::array<long long, 3>> es;
  std::vector<long long> cur;

  explicit Solver(int n_, const std::vector<std::array<long long, 3>>& es_) : n(n_), es(es_), cur(es_.size()) {
    for (std::size_t i = 0; i < es.size(); ++i) cur[i] = es[i][2];
  }

  long long mst() {
    std::vector<int> ids(es.size());
    for (int i = 0; i < int(es.size()); ++i) ids[i] = i;
    std::sort(ids.begin(), ids.end(), [&](int a, int b) { return cur[a] != cur[b] ? cur[a] < cur[b] : a < b; });
    std::vector<int> p(std::size_t(n), -1);
    long long s = 0;
    for (const int id : ids) {
      int a = int(es[id][0]), b = int(es[id][1]);
      while (p[a] >= 0) a = p[a];
      while (p[b] >= 0) b = p[b];
      if (a == b) continue;
      if (p[a] > p[b]) std::swap(a, b);
      p[a] += p[b], p[b] = a, s += cur[id];
    }
    return s;
  }

  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    std::vector<long long> ans;
    for (const auto& e : ops) {
      cur[int(e[0])] = e[1];
      ans.push_back(mst());
    }
    return ans;
  }
};
