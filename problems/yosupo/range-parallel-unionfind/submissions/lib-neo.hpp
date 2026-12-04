#pragma once
// 区間並列の併合を、NeoLibrary の RangeParallelUnionFind で解く。X は成分の和を持って併合のたびに足す。
#include <array>
#include <utility>
#include <vector>
#include "neo/base/ds/set/RangeParallelUnionFind.hpp"

struct Solver {
  static constexpr long long MOD = 998244353;
  int n;
  std::vector<int> x;
  std::vector<std::array<int, 3>> qs;
  std::vector<int> ans;

  Solver(int n_, std::vector<int> x_, std::vector<std::array<int, 3>> qs_) : n(n_), x(std::move(x_)), qs(std::move(qs_)) {}
  void run() {
    RangeParallelUnionFind uf(n);
    std::vector<long long> sum(x.begin(), x.end());
    long long cur = 0;
    ans.clear(), ans.reserve(qs.size());
    for (const auto &e : qs) {
      uf.unite(e[0], e[1], e[2], [&](int keep, int gone) {
        cur = (cur + sum[keep] * sum[gone]) % MOD;
        sum[keep] = (sum[keep] + sum[gone]) % MOD;
      });
      ans.push_back((int)cur);
    }
  }
  const std::vector<int> &answers() const { return ans; }
};
