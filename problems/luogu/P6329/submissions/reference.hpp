#pragma once
// 期待出力を作る参照実装。重心分解をして、重心 c ごとに「c からの距離」をそのまま添字にした Fenwick 木 F_c と、
// 根でない重心 c に「parent(c) からの距離」を添字にした G_c を持つ。辺の重みは 1 なので、座標圧縮をしない。
// 復号は run の中で行う (オンラインの性質を保つ)。再帰しない。
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::vector<int>> g;
  std::vector<int> par;
  std::vector<std::vector<std::pair<int, int>>> rec;  // 頂点ごとの (重心, 距離)。手前が先頭
  std::vector<std::vector<long long>> fw, gw;
  std::vector<long long> val;

  Solver(int n_, const std::vector<long long>& values, const std::vector<std::array<int, 2>>& es)
      : n(n_), g(std::size_t(n_)), par(std::size_t(n_), -1), rec(std::size_t(n_)), val(values) {
    for (const auto& e : es) g[e[0]].push_back(e[1]), g[e[1]].push_back(e[0]);
    if (n <= 0) return;
    // 重心分解。成分を集めて重心を選び、重心からの距離を成分の頂点に配る。
    std::vector<char> dead(std::size_t(n), 0);
    std::vector<int> sz(std::size_t(n), 0), p1(std::size_t(n), -1), p2(std::size_t(n), -1), dist(std::size_t(n), 0);
    std::vector<int> comp, q;
    comp.reserve(std::size_t(n)), q.reserve(std::size_t(n));
    std::vector<std::pair<int, int>> stk;
    stk.reserve(std::size_t(n));
    stk.push_back({0, -1});
    while (!stk.empty()) {
      const int r = stk.back().first, pc = stk.back().second;
      stk.pop_back();
      comp.clear(), comp.push_back(r), p1[r] = -1;
      for (std::size_t i = 0; i < comp.size(); ++i) {
        const int v = comp[i];
        for (const int u : g[v])
          if (!dead[u] && u != p1[v]) p1[u] = v, comp.push_back(u);
      }
      const int total = int(comp.size());
      for (int i = total; i--;) {
        const int v = comp[i];
        int s2 = 1;
        for (const int u : g[v])
          if (!dead[u] && p1[u] == v) s2 += sz[u];
        sz[v] = s2;
      }
      int c = r;
      for (const int u : comp) {
        int mx = total - sz[u];
        for (const int v : g[u])
          if (!dead[v] && p1[v] == u && sz[v] > mx) mx = sz[v];
        if (mx * 2 <= total) {
          c = u;
          break;
        }
      }
      par[c] = pc;
      q.clear(), q.push_back(c), p2[c] = -1, dist[c] = 0;
      for (std::size_t i = 0; i < q.size(); ++i) {
        const int v = q[i];
        rec[v].push_back({c, dist[v]});
        for (const int u : g[v])
          if (!dead[u] && u != p2[v]) p2[u] = v, dist[u] = dist[v] + 1, q.push_back(u);
      }
      dead[c] = 1;
      for (const int u : g[c])
        if (!dead[u]) stk.push_back({u, c});
    }
    // 祖先の並びを、手前 (自分) が先頭になるよう反転する。
    for (int v = 0; v < n; ++v) std::reverse(rec[v].begin(), rec[v].end());
    // 重心ごとの最大距離と、Fenwick 木の枠。
    std::vector<int> maxd(std::size_t(n), 0), maxg(std::size_t(n), -1);
    for (int v = 0; v < n; ++v) {
      const auto& r = rec[v];
      for (std::size_t i = 0; i < r.size(); ++i) {
        if (r[i].second > maxd[r[i].first]) maxd[r[i].first] = r[i].second;
        if (i + 1 < r.size() && r[i + 1].second > maxg[r[i].first]) maxg[r[i].first] = r[i + 1].second;
      }
    }
    fw.resize(std::size_t(n)), gw.resize(std::size_t(n));
    for (int c = 0; c < n; ++c) {
      fw[c].assign(std::size_t(maxd[c]) + 2, 0);
      gw[c].assign(maxg[c] >= 0 ? std::size_t(maxg[c]) + 2 : 1, 0);
    }
    // 初期の値を入れる (構築の一部として計測区間の外で行う)。
    for (int v = 0; v < n; ++v) {
      if (!val[v]) continue;
      const auto& r = rec[v];
      for (std::size_t i = 0; i < r.size(); ++i) {
        bit_add(fw[r[i].first], r[i].second, val[v]);
        if (i + 1 < r.size()) bit_add(gw[r[i].first], r[i + 1].second, val[v]);
      }
    }
  }
  static void bit_add(std::vector<long long>& b, int d, long long x) {
    for (int i = d + 1, len = int(b.size()) - 1; i <= len; i += i & -i) b[i] += x;
  }
  static long long bit_pref(const std::vector<long long>& b, long long d) {
    if (d < 0) return 0;
    const int len = int(b.size()) - 1;
    if (d > len - 1) d = len - 1;
    long long s = 0;
    for (int i = int(d) + 1; i > 0; i -= i & -i) s += b[i];
    return s;
  }
  std::vector<long long> run(const std::vector<std::array<long long, 3>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    long long last = 0;
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int x = int((e[1] ^ last) - 1);
        const long long k = e[2] ^ last;
        const auto& r = rec[x];
        long long s = bit_pref(fw[r[0].first], k);
        int prev = r[0].first;
        for (std::size_t i = 1; i < r.size(); ++i) {
          const int c = r[i].first;
          const long long d = r[i].second;
          if (k >= d) {
            const long long kk = k - d;
            s += bit_pref(fw[c], kk) - bit_pref(gw[prev], kk);
          }
          prev = c;
        }
        ans.push_back(s), last = s;
      } else {
        const int x = int((e[1] ^ last) - 1);
        const long long y = e[2] ^ last;
        const long long delta = y - val[x];
        val[x] = y;
        const auto& r = rec[x];
        for (std::size_t i = 0; i < r.size(); ++i) {
          bit_add(fw[r[i].first], r[i].second, delta);
          if (i + 1 < r.size()) bit_add(gw[r[i].first], r[i + 1].second, delta);
        }
      }
    }
    return ans;
  }
};
