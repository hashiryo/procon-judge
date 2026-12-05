#pragma once
// 参照実装。NeoLibrary を include しない。次数 1 の頂点を優先度つき待ち行列 (最小の頂点が先) から取り、隣の頂点は
// 葉の隣接リストを走査して生きているものを探す。葉を選ぶ所が O(n log n)。
#include <functional>
#include <queue>
#include <utility>
#include <vector>

struct Solver {
  vector<int> encode(int n, const vector<pair<int, int>> &edges) {
    if (n <= 2) return {};
    vector<vector<int>> adj(n);
    for (auto [a, b] : edges) adj[a].push_back(b), adj[b].push_back(a);
    vector<int> deg(n);
    vector<char> alive(n, 1);
    priority_queue<int, vector<int>, greater<int>> pq;
    for (int v = 0; v < n; ++v) {
      deg[v] = (int)adj[v].size();
      if (deg[v] == 1) pq.push(v);
    }
    vector<int> code;
    code.reserve(n - 2);
    while ((int)code.size() < n - 2) {
      int leaf;
      do leaf = pq.top(), pq.pop();
      while (!alive[leaf] || deg[leaf] != 1);
      int p = -1;
      for (int u : adj[leaf])
        if (alive[u]) {
          p = u;
          break;
        }
      code.push_back(p);
      alive[leaf] = 0, deg[leaf] = 0, --deg[p];
      if (deg[p] == 1) pq.push(p);
    }
    return code;
  }
  vector<pair<int, int>> decode(const vector<int> &code) {
    const int n = (int)code.size() + 2;
    vector<int> deg(n, 1);
    for (int c : code) ++deg[c];
    priority_queue<int, vector<int>, greater<int>> pq;
    for (int v = 0; v < n; ++v)
      if (deg[v] == 1) pq.push(v);
    vector<pair<int, int>> edges;
    edges.reserve(n - 1);
    for (int c : code) {
      int leaf;
      do leaf = pq.top(), pq.pop();
      while (deg[leaf] != 1);
      edges.push_back({leaf, c});
      deg[leaf] = 0, --deg[c];
      if (deg[c] == 1) pq.push(c);
    }
    int hi = -1, lo = -1;
    for (int v = n - 1; v >= 0 && lo < 0; --v)
      if (deg[v] == 1) {
        if (hi < 0) hi = v;
        else lo = v;
      }
    edges.push_back({lo, hi});
    return edges;
  }
};
