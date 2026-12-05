#pragma once
#include <array>
#include <utility>
#include <vector>
#include "neo/base/ds/seq/RangeSortSequence.hpp"

// 998244353 の 1 次関数 f(x) = a x + b の合成。op(x, y) は「x のあとに y」。
struct Affine998 {
  struct T {
    unsigned a, b;
  };
  static constexpr unsigned MD = 998244353;
  static T ti() { return {1, 0}; }
  static T op(T x, T y) {
    return {unsigned((unsigned long long)y.a * x.a % MD), unsigned(((unsigned long long)y.a * x.b + y.b) % MD)};
  }
};

struct Solver {
  int n;
  const std::vector<std::array<i64, 5>> &qs;
  RangeSortSequence<Affine998, i64> seq;
  std::vector<i64> ans;

  Solver(int n_, const std::vector<std::array<i64, 3>> &init, const std::vector<std::array<i64, 5>> &queries)
      : n(n_), qs(queries), seq(make_init(init), make_keys(init, queries)) {
    ans.reserve(queries.size());
  }

  static std::vector<std::pair<i64, Affine998::T>> make_init(const std::vector<std::array<i64, 3>> &init) {
    std::vector<std::pair<i64, Affine998::T>> v(init.size());
    for (std::size_t i = 0; i < init.size(); ++i)
      v[i] = {init[i][0], {unsigned(init[i][1]), unsigned(init[i][2])}};
    return v;
  }

  // はじめの列の p と、タイプ 0 のクエリの p を全部集める。問題の制約で p はすべて異なる。
  static std::vector<i64> make_keys(const std::vector<std::array<i64, 3>> &init,
                                    const std::vector<std::array<i64, 5>> &queries) {
    std::vector<i64> keys;
    keys.reserve(init.size() + queries.size());
    for (const auto &e : init) keys.push_back(e[0]);
    for (const auto &e : queries)
      if (e[0] == 0) keys.push_back(e[2]);
    return keys;
  }

  void run() {
    for (const auto &e : qs) {
      const int t = int(e[0]);
      if (t == 0) {
        seq.point_set(int(e[1]), e[2], {unsigned(e[3]), unsigned(e[4])});
      } else if (t == 1) {
        const Affine998::T f = seq.prod(int(e[1]), int(e[2]));
        ans.push_back(((unsigned long long)f.a * (unsigned long long)e[3] + f.b) % Affine998::MD);
      } else {
        seq.sort(int(e[1]), int(e[2]), t == 3);
      }
    }
  }

  const std::vector<i64> &answer() const { return ans; }
};
