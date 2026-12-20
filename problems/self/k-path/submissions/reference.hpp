#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。決定的で、全ケースで正しい答えを出す。
// - k <= 0 か k > n なら空、k = 1 なら {0}、k = 2 なら辺を直接探す。
// - n <= 16 なら DFS の全探索 (すべての単純道を試す)。
// - それより大きい n は固定の種のカラーコーディング。頂点を k 色に塗り、2^k の素直な表の DP
//   (dp[S][v] は色がちょうど S の道で v で終わるものがあるか) で色がすべて異なる k 頂点の道を探す。
//   1 回の塗りで k 頂点の道が色がすべて異なる確率は p = k! / k^k で、R 回塗って見つからない確率は
//   (1 - p)^R 以下。これが 1e-6 以下になる最小の R を k ごとに使う (k = 6 で 889)。
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

namespace k_path_reference {
inline int rounds_for(int k) {
  long double p = 1;
  for (int i = 1; i <= k; ++i) p *= (long double)i / k;
  if (p >= 1) return 1;
  return (int)std::ceil(std::log(1e-6L) / std::log1p(-p));
}
inline unsigned long long sm_next(unsigned long long &state) {
  unsigned long long z = (state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
}  // namespace k_path_reference

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  if (k <= 0 || k > n) return {};
  if (k == 1) return {0};
  std::vector<std::vector<int>> adj(n);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  for (auto &a : adj) std::sort(a.begin(), a.end());
  if (k == 2) {
    for (int v = 0; v < n; ++v)
      if (!adj[v].empty()) return {v, adj[v][0]};
    return {};
  }
  if (n <= 16) {
    std::vector<char> used(n, 0);
    std::vector<int> path;
    auto dfs = [&](auto &&self, int u) -> bool {
      if ((int)path.size() == k) return true;
      for (int v : adj[u]) {
        if (used[v]) continue;
        used[v] = 1;
        path.push_back(v);
        if (self(self, v)) return true;
        path.pop_back();
        used[v] = 0;
      }
      return false;
    };
    for (int s = 0; s < n; ++s) {
      std::fill(used.begin(), used.end(), 0);
      path.clear();
      used[s] = 1;
      path.push_back(s);
      if (dfs(dfs, s)) return path;
    }
    return {};
  }
  const int full = (1 << k) - 1;
  const int rounds = k_path_reference::rounds_for(k);
  unsigned long long state = 0x5a17c0de9b1e3779ULL;
  for (int round = 0; round < rounds; ++round) {
    std::vector<int> col(n);
    for (int v = 0; v < n; ++v)
      col[v] = int((static_cast<unsigned __int128>(k_path_reference::sm_next(state)) * k) >> 64);
    std::vector<std::vector<unsigned char>> dp(1 << k, std::vector<unsigned char>(n, 0));
    for (int v = 0; v < n; ++v) dp[1 << col[v]][v] = 1;
    for (int S = 1; S < full; ++S) {
      for (int v = 0; v < n; ++v) {
        if (!dp[S][v]) continue;
        for (int u : adj[v]) {
          const int b = 1 << col[u];
          if (S & b) continue;
          dp[S | b][u] = 1;
        }
      }
    }
    int last = -1;
    for (int v = 0; v < n; ++v)
      if (dp[full][v]) {
        last = v;
        break;
      }
    if (last < 0) continue;
    std::vector<int> path(k);
    int v = last, S = full;
    path[k - 1] = v;
    for (int d = k - 1; d > 0; --d) {
      const int prevS = S ^ (1 << col[v]);
      int u = -1;
      for (int w : adj[v])
        if ((prevS >> col[w] & 1) && dp[prevS][w]) {
          u = w;
          break;
        }
      assert(u >= 0);
      path[d - 1] = u;
      v = u, S = prevS;
    }
    return path;
  }
  return {};
}
