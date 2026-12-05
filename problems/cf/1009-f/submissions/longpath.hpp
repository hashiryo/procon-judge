#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
// 長さ優先の分解を、ライブラリの部品を使わずに提出の中で手で書いた版。辺の列から自分で隣接の CSR を組み、
// 根 0 から幅優先で親と深さを出し、幅優先の逆順で高さと長い子を決め、道ごとに深さの DP の区間を配る。
// lib-neo.hpp と同じ算法を、骨格 Tree と LongPathDecomposition を使わずに書いたもの。
struct Solver {
  int n;
  const std::vector<std::array<int, 2>> &es;
  Solver(int n_, const std::vector<std::array<int, 2>> &es_) : n(n_), es(es_) {}
  std::vector<int> run() {
    std::vector<int> ans(std::size_t(n), 0);
    if (n <= 0) return ans;
    // 隣接の CSR。
    std::vector<int> astart(std::size_t(n) + 1, 0), ato(2 * std::size_t(n - 1));
    for (const auto &e : es) ++astart[std::size_t(e[0]) + 1], ++astart[std::size_t(e[1]) + 1];
    for (int v = 0; v < n; ++v) astart[std::size_t(v) + 1] += astart[std::size_t(v)];
    {
      std::vector<int> f(astart.begin(), astart.end() - 1);
      for (const auto &e : es) ato[std::size_t(f[e[0]]++)] = e[1], ato[std::size_t(f[e[1]]++)] = e[0];
    }
    // 根 0 から幅優先。親と深さと、親が子より先に来る順。
    std::vector<int> par(std::size_t(n), -2), dep(std::size_t(n), 0), ord;
    ord.reserve(std::size_t(n));
    par[0] = -1, ord.push_back(0);
    for (std::size_t i = 0; i < ord.size(); ++i) {
      const int v = ord[i];
      for (int j = astart[std::size_t(v)]; j < astart[std::size_t(v) + 1]; ++j) {
        const int u = ato[std::size_t(j)];
        if (par[std::size_t(u)] != -2) continue;
        par[std::size_t(u)] = v, dep[std::size_t(u)] = dep[std::size_t(v)] + 1, ord.push_back(u);
      }
    }
    // 高さと長い子 (幅優先の逆順)。同じ高さの子が複数あるときは、先に出会う方を残す。
    std::vector<int> height(std::size_t(n), 0), longc(std::size_t(n), -1);
    for (int i = n; i-- > 0;) {
      const int v = ord[std::size_t(i)], p = par[std::size_t(v)];
      if (p < 0) continue;
      const int h = height[std::size_t(v)] + 1;
      if (h >= height[std::size_t(p)]) height[std::size_t(p)] = h, longc[std::size_t(p)] = v;
    }
    // 道ごとの区間。道の頭は根か、長い子でない子。
    std::vector<int> index(std::size_t(n), 0);
    int cur = 0;
    for (int i = 0; i < n; ++i) {
      const int v = ord[std::size_t(i)], p = par[std::size_t(v)];
      if (p >= 0 && longc[std::size_t(p)] == v) continue;
      for (int x = v, k = cur; x >= 0; x = longc[std::size_t(x)], ++k) index[std::size_t(x)] = k;
      cur += height[std::size_t(v)] + 1;
    }
    // 深さの DP。幅優先の逆順は子が親より先。答えは併合のついでに (数, 深さ) の最大として直す。
    std::vector<int> dp(n);
    for (int i = n; i-- > 0;) {
      const int v = ord[std::size_t(i)], base = index[std::size_t(v)], lc = longc[std::size_t(v)];
      dp[std::size_t(base)] = 1;
      int best = lc >= 0 ? ans[std::size_t(lc)] + 1 : 0;
      for (int j = astart[std::size_t(v)]; j < astart[std::size_t(v) + 1]; ++j) {
        const int c = ato[std::size_t(j)];
        if (par[std::size_t(c)] != v || c == lc) continue;
        const int src = index[std::size_t(c)], len = height[std::size_t(c)] + 1;
        for (int k = 0; k < len; ++k) {
          dp[std::size_t(base + 1 + k)] += dp[std::size_t(src + k)];
          const int d = k + 1;
          if (dp[std::size_t(base + d)] > dp[std::size_t(base + best)] ||
              (dp[std::size_t(base + d)] == dp[std::size_t(base + best)] && d < best))
            best = d;
        }
      }
      // 最大の数が 1 なら、深さ 0 (自分だけ) と同じ数なので浅い方を取る。
      if (dp[std::size_t(base + best)] == 1) best = 0;
      ans[std::size_t(v)] = best;
    }
    return ans;
  }
};
