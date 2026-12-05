#pragma once
// 愚直解。次数 1 の頂点を毎回 0 番から走査して選ぶ O(n^2)。小さい入力 (gen.py の seed 1000 以上) だけで使う。
#include <utility>
#include <vector>

struct Solver {
  vector<int> encode(int n, const vector<pair<int, int>> &edges) {
    if (n <= 2) return {};
    vector<vector<int>> adj(n);
    for (auto [a, b] : edges) adj[a].push_back(b), adj[b].push_back(a);
    vector<char> alive(n, 1);
    vector<int> deg(n);
    for (int v = 0; v < n; ++v) deg[v] = (int)adj[v].size();
    vector<int> code;
    for (int t = 0; t < n - 2; ++t) {
      int leaf = -1;
      for (int v = 0; v < n; ++v)
        if (alive[v] && deg[v] == 1) {
          leaf = v;
          break;
        }
      int p = -1;
      for (int u : adj[leaf])
        if (alive[u]) {
          p = u;
          break;
        }
      code.push_back(p);
      alive[leaf] = 0, deg[leaf] = 0, --deg[p];
    }
    return code;
  }
  vector<pair<int, int>> decode(const vector<int> &code) {
    const int n = (int)code.size() + 2;
    vector<int> deg(n, 1);
    for (int c : code) ++deg[c];
    vector<char> alive(n, 1);
    vector<pair<int, int>> edges;
    for (int c : code) {
      int leaf = -1;
      for (int v = 0; v < n; ++v)
        if (alive[v] && deg[v] == 1) {
          leaf = v;
          break;
        }
      edges.push_back({leaf, c});
      alive[leaf] = 0, deg[leaf] = 0, --deg[c];
    }
    int u = -1, w = -1;
    for (int v = 0; v < n; ++v)
      if (alive[v]) {
        if (u < 0) u = v;
        else w = v;
      }
    edges.push_back({u, w});
    return edges;
  }
};
