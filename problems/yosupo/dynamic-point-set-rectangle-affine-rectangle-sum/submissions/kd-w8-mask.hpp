#pragma once
// 2 次元の点の集合への矩形の作用 (affine) と矩形の和 (動的)。8 分の KD 木 (_shared/kd/Kd8.hpp) で、値に (和, 有効な点の数) を持つ。
// kd-w8.hpp の選ばれていない所に単位元を畳む版 (MASK)。
#include <array>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/kd/Kd8.hpp"

struct Solver {
  using i64 = long long;
  using Z = ZMod<998244353>;
  struct Mon {
    struct T {
      Z s;
      int c;
    };
    using E = std::array<Z, 2>;
    using commute = void;
    static T ti() { return {Z(0), 0}; }
    static T op(const T &a, const T &b) { return {a.s + b.s, a.c + b.c}; }
    static void mp(T &v, const E &f) { v.s = f[0] * v.s + f[1] * Z(v.c); }
    static void cp(E &pre, const E &suf) { pre = {suf[0] * pre[0], suf[0] * pre[1] + suf[1]}; }
  };

  std::vector<std::array<int, 2>> pt;
  std::vector<Mon::T> init;
  Kd8<int, 2, Mon, 8, true> kd;
  int n0;
  const std::vector<std::array<i64, 7>> &queries;
  std::vector<i64> ans;

  Solver(const std::vector<std::array<i64, 3>> &points,
         const std::vector<std::array<i64, 2>> &spots,
         const std::vector<std::array<i64, 7>> &queries_)
      : n0((int)points.size()), queries(queries_) {
    const int m = n0 + (int)spots.size();
    pt.resize(m), init.resize(m);
    for (int i = 0; i < n0; ++i)
      pt[i] = {(int)points[i][0], (int)points[i][1]}, init[i] = {Z(points[i][2]), 1};
    for (int i = 0; i < (int)spots.size(); ++i)
      pt[n0 + i] = {(int)spots[i][0], (int)spots[i][1]}, init[n0 + i] = {Z(0), 0};
    kd = Kd8<int, 2, Mon, 8, true>(pt, init);
  }

  void run() {
    int nxt = n0;
    for (const auto &e : queries) {
      const int kind = (int)e[0];
      if (kind == 0) kd.set(nxt++, {Z(e[3]), 1});
      else if (kind == 1) kd.set((int)e[1], {Z(e[2]), 1});
      else if (kind == 2) ans.push_back((i64)kd.prod({(int)e[1], (int)e[2]}, {(int)e[3], (int)e[4]}).s.val());
      else kd.apply({(int)e[1], (int)e[2]}, {(int)e[3], (int)e[4]}, {Z(e[5]), Z(e[6])});
    }
  }

  const std::vector<i64> &answers() const { return ans; }
};
