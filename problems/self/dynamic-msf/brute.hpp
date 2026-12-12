#pragma once
// 愚直解 (pj testdata crosscheck 用)。操作を順に再生し、問いのたびに生きている辺で Kruskal をやり直す。
// 平行辺と自己ループを受け、同じ端点の辺の削除は最後に足した辺から行う。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<int> eu, ev;
  std::vector<long long> ew;
  std::vector<char> alive;
  std::map<std::pair<int, int>, std::vector<int>> stk;

  explicit Solver(int n_) : n(n_) {}

  long long msf() {
    std::vector<int> ids;
    for (int i = 0; i < int(eu.size()); ++i)
      if (alive[i]) ids.push_back(i);
    std::sort(ids.begin(), ids.end(), [&](int a, int b) { return ew[a] != ew[b] ? ew[a] < ew[b] : a < b; });
    std::vector<int> p(std::size_t(n), -1);
    long long s = 0;
    for (const int id : ids) {
      int a = eu[id], b = ev[id];
      while (p[a] >= 0) a = p[a];
      while (p[b] >= 0) b = p[b];
      if (a == b) continue;
      if (p[a] > p[b]) std::swap(a, b);
      p[a] += p[b], p[b] = a, s += ew[id];
    }
    return s;
  }

  std::vector<long long> run(const std::vector<std::array<long long, 4>>& ops) {
    std::vector<long long> ans;
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int id = int(eu.size());
        eu.push_back(int(e[1])), ev.push_back(int(e[2])), ew.push_back(e[3]), alive.push_back(1);
        stk[{std::min(int(e[1]), int(e[2])), std::max(int(e[1]), int(e[2]))}].push_back(id);
      } else if (e[0] == 1) {
        auto it = stk.find({std::min(int(e[1]), int(e[2])), std::max(int(e[1]), int(e[2]))});
        alive[it->second.back()] = 0;
        it->second.pop_back();
      } else {
        ans.push_back(msf());
      }
    }
    return ans;
  }
};
