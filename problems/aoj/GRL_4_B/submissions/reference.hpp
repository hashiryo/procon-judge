#pragma once
// 参照実装 (提出でもある)。DFS の帰りがけに頂点を積み、最後に逆順にするとトポロジカル順になる。
// 深い DAG でも再帰の深さで落ちないよう、行きがけの深さ優先を手で回す。
#include <algorithm>
#include <utility>
#include <vector>

inline std::vector<int> run(int n, const std::vector<std::pair<int, int>> &edges) {
  std::vector<std::vector<int>> adj(n);
  for (auto [u, v] : edges) adj[u].push_back(v);
  std::vector<char> used(n, 0);
  std::vector<int> order;
  order.reserve(n);
  std::vector<std::pair<int, int>> st;  // (頂点, 次に見る隣接の番号)
  for (int r = 0; r < n; ++r) {
    if (used[r]) continue;
    used[r] = 1;
    st.push_back({r, 0});
    while (!st.empty()) {
      const int v = st.back().first;
      int &idx = st.back().second;
      if (idx < (int)adj[v].size()) {
        const int u = adj[v][idx++];
        if (!used[u]) used[u] = 1, st.push_back({u, 0});
      } else {
        order.push_back(v);
        st.pop_back();
      }
    }
  }
  std::reverse(order.begin(), order.end());
  return order;
}
