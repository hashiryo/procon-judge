#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。
// 素直な木分解の上の DP。袋の状態を配列で持ち、袋の木を根 0 からたどって子から親へ足し上げる。
// 分解は入力をそのまま使い、袋の頂点の並びと袋の木の辺を vector に写してから使う。
// 辺の有無は隣接リストを sort して二分探索で引く。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

namespace treewidth_dp_reference {
constexpr int MOD = 998244353;
inline int add_mod(int a, int b) {
  const int s = a + b;
  return s >= MOD ? s - MOD : s;
}
inline int mul_mod(int a, int b) { return int((long long)a * b % MOD); }
}  // namespace treewidth_dp_reference

inline std::pair<int, int> solve(int n, const std::vector<std::array<int, 2>> &es, int c,
                                 const std::vector<int> &bag_start,
                                 const std::vector<int> &bag_vertex,
                                 const std::vector<std::array<int, 2>> &tree_edges) {
  using namespace treewidth_dp_reference;
  if (n == 0) return {1, 1};
  std::vector<std::vector<int>> bags(n);
  for (int u = 0; u < n; ++u)
    for (int i = bag_start[u]; i < bag_start[u + 1]; ++i) bags[u].push_back(bag_vertex[i]);
  std::vector<std::vector<int>> adj(n);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (u == v) continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  for (int v = 0; v < n; ++v) {
    auto &a = adj[v];
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
  }
  auto linked = [&](int u, int v) { return std::binary_search(adj[u].begin(), adj[u].end(), v); };
  // 袋の木を根 0 からたどる。
  std::vector<int> parent(n, -1);
  std::vector<std::vector<int>> children(n);
  for (const auto &te : tree_edges) {
    parent[te[1]] = te[0];
    children[te[0]].push_back(te[1]);
  }
  std::vector<int> order;
  order.reserve(n);
  {
    std::vector<int> stack = {0};
    while (!stack.empty()) {
      const int u = stack.back();
      stack.pop_back();
      order.push_back(u);
      for (int w : children[u]) stack.push_back(w);
    }
  }
  assert((int)order.size() == n);

  // 独立集合の数。
  std::vector<std::vector<int>> dp_ind(n);
  for (int u = 0; u < n; ++u) {
    const int k = (int)bags[u].size();
    dp_ind[u].assign(1 << k, 0);
    for (int s = 0; s < (1 << k); ++s) {
      bool ok = true;
      for (int i = 0; i < k && ok; ++i)
        if ((s >> i) & 1)
          for (int j = i + 1; j < k; ++j)
            if (((s >> j) & 1) && linked(bags[u][i], bags[u][j])) ok = false;
      dp_ind[u][s] = ok ? 1 : 0;
    }
  }
  for (int idx = n - 1; idx >= 1; --idx) {
    const int u = order[idx], p = parent[u];
    const int ku = (int)bags[u].size(), kp = (int)bags[p].size();
    std::vector<int> where(ku, -1);
    for (int i = 0; i < ku; ++i)
      for (int j = 0; j < kp; ++j)
        if (bags[u][i] == bags[p][j]) where[i] = j;
    int shared_mask = 0;
    for (int i = 0; i < ku; ++i)
      if (where[i] >= 0) shared_mask |= 1 << where[i];
    std::vector<int> sums(1 << kp, 0);
    for (int t = 0; t < (1 << ku); ++t) {
      int key = 0;
      for (int i = 0; i < ku; ++i)
        if (where[i] >= 0 && ((t >> i) & 1)) key |= 1 << where[i];
      sums[key] = add_mod(sums[key], dp_ind[u][t]);
    }
    for (int s = 0; s < (1 << kp); ++s) dp_ind[p][s] = mul_mod(dp_ind[p][s], sums[s & shared_mask]);
  }
  int ind_ans = 0;
  for (int v : dp_ind[0]) ind_ans = add_mod(ind_ans, v);

  // c 色の塗り分けの数。
  int powc[4];
  powc[0] = 1;
  for (int i = 1; i < 4; ++i) powc[i] = powc[i - 1] * c;
  std::vector<std::vector<int>> dp_col(n);
  for (int u = 0; u < n; ++u) {
    const int k = (int)bags[u].size();
    const int states = powc[k];
    dp_col[u].assign(states, 0);
    for (int s = 0; s < states; ++s) {
      int col[3], x = s;
      for (int i = 0; i < k; ++i) {
        col[i] = x % c;
        x /= c;
      }
      bool ok = true;
      for (int i = 0; i < k && ok; ++i)
        for (int j = i + 1; j < k; ++j)
          if (col[i] == col[j] && linked(bags[u][i], bags[u][j])) ok = false;
      dp_col[u][s] = ok ? 1 : 0;
    }
  }
  for (int idx = n - 1; idx >= 1; --idx) {
    const int u = order[idx], p = parent[u];
    const int ku = (int)bags[u].size(), kp = (int)bags[p].size();
    std::vector<int> where(ku, -1);
    for (int i = 0; i < ku; ++i)
      for (int j = 0; j < kp; ++j)
        if (bags[u][i] == bags[p][j]) where[i] = j;
    const int states_u = powc[ku], states_p = powc[kp];
    std::vector<int> sums(states_p, 0);
    for (int t = 0; t < states_u; ++t) {
      int col[3], x = t;
      for (int i = 0; i < ku; ++i) {
        col[i] = x % c;
        x /= c;
      }
      int key = 0;
      for (int i = 0; i < ku; ++i)
        if (where[i] >= 0) key += col[i] * powc[where[i]];
      sums[key] = add_mod(sums[key], dp_col[u][t]);
    }
    for (int s = 0; s < states_p; ++s) {
      int col[3], x = s;
      for (int i = 0; i < kp; ++i) {
        col[i] = x % c;
        x /= c;
      }
      int key = 0;
      for (int i = 0; i < ku; ++i) {
        const int j = where[i];
        if (j >= 0) key += col[j] * powc[j];
      }
      dp_col[p][s] = mul_mod(dp_col[p][s], sums[key]);
    }
  }
  int col_ans = 0;
  for (int v : dp_col[0]) col_ans = add_mod(col_ans, v);
  return {ind_ans, col_ans};
}
