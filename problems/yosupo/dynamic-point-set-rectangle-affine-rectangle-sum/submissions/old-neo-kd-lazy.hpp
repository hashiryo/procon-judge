#pragma once
// 比べる相手。NeoLibrary の 2026-12-30 までの KdLazy (_shared/old-neo/KdLazy.hpp に写し) を使う。
// 2 次元の点の集合への矩形の作用 (affine) と矩形の和 (動的)。
// 後から足す点の座標も先に分かるので、まだ足していない点を (和 0, 数 0) で木に置いておき、
// 足したときに set で (重み, 1) にする。affine の b は点の数に掛かるので、値に点の数を並べて
// 持つ (neo/base/ds/kd/KdLazy.hpp)。
#include <array>
#include <vector>
#include "_shared/old-neo/KdLazy.hpp"

struct Solver {
  static constexpr unsigned MOD = 998244353;
  using i64 = long long;
  // 和 mod p と、有効な点の数。
  struct SumCnt {
    unsigned s;
    int c;
  };
  struct Mon {
    using T = SumCnt;
    static T ti() { return {0, 0}; }
    static T op(T a, T b) { return {(unsigned)((a.s + (unsigned long long)b.s) % MOD), a.c + b.c}; }
  };
  // 作用 v -> a v + b。
  struct Aff {
    using E = std::array<unsigned, 2>;
    static void mp(SumCnt &v, const E &f) {
      v.s = (unsigned)(((unsigned long long)f[0] * v.s + (unsigned long long)f[1] * (unsigned)v.c) % MOD);
    }
    static void cp(E &pre, const E &suf) {
      pre = {(unsigned)((unsigned long long)suf[0] * pre[0] % MOD),
             (unsigned)(((unsigned long long)suf[0] * pre[1] + suf[1]) % MOD)};
    }
  };

  std::vector<std::array<int, 2>> pt;
  std::vector<SumCnt> init;
  old_neo::KdLazy<int, 2, Mon, Aff> kd;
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
      pt[i] = {(int)points[i][0], (int)points[i][1]}, init[i] = {(unsigned)(points[i][2] % MOD), 1};
    for (int i = 0; i < (int)spots.size(); ++i)
      pt[n0 + i] = {(int)spots[i][0], (int)spots[i][1]}, init[n0 + i] = {0, 0};
    kd = old_neo::KdLazy<int, 2, Mon, Aff>(pt, init);
  }

  void run() {
    int nxt = n0;
    for (const auto &e : queries) {
      const int kind = (int)e[0];
      if (kind == 0) kd.set(nxt++, {(unsigned)(e[3] % MOD), 1});
      else if (kind == 1) kd.set((int)e[1], {(unsigned)(e[2] % MOD), 1});
      else if (kind == 2) ans.push_back((i64)kd.prod({(int)e[1], (int)e[2]}, {(int)e[3], (int)e[4]}).s);
      else kd.apply({(int)e[1], (int)e[2]}, {(int)e[3], (int)e[4]},
                    {(unsigned)(e[5] % MOD), (unsigned)(e[6] % MOD)});
    }
  }

  const std::vector<i64> &answers() const { return ans; }
};
