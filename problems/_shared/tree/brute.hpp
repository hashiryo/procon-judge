#pragma once
// 根を決めて木を回る愚直解の土台。
// 辺の列 (無向、0-indexed) と根から、反復の DFS (再帰しない) で親、深さ、部分木の大きさ、行きがけ順、帰りがけ順、部分木の Euler tour の区間を出す。
// 素朴な lca (深さをそろえて 1 つずつ上がる) と、2 点の道の頂点の列も置く。
// 各問題の crosscheck の愚直解 (brute.hpp) が、これを include して自分の答えを書く。
// 連結な木だけを前提にする (森は受けない)。
// 頂点は 0 から n - 1。入力が 1-indexed なら、呼ぶ側で 1 を引く。
#include <cassert>
#include <vector>

struct BruteTree {
  int n = 0, root = 0;
  // par[v] は根で -1。depth は根が 0。
  // 部分木 v は行きがけ順の区間 [tin[v], tout[v]) に入る (tout[v] = tin[v] + subsize[v])。
  std::vector<int> par, depth, subsize, tin, tout;
  // pre は行きがけ順、post は帰りがけ順の頂点の並び。
  std::vector<int> pre, post;

  BruteTree() = default;

  // 辺の列から根を決めて回る。es の要素は構造化束縛で [u, v] に分けられる型 (array、pair)。
  template <class Es>
  BruteTree(int n, const Es& es, int root) {
    build(n, es, root);
  }

  template <class Es>
  void build(int n_, const Es& es, int root_) {
    n = n_, root = root_;
    std::vector<std::vector<int>> adj(n);
    for (const auto& e : es) {
      const auto& [u, v] = e;
      adj[u].push_back(v);
      adj[v].push_back(u);
    }
    par.assign(n, -2);
    depth.assign(n, 0);
    subsize.assign(n, 1);
    tin.assign(n, -1);
    tout.assign(n, -1);
    pre.clear();
    pre.reserve(n);
    post.clear();
    post.reserve(n);
    // 再帰の代わりに、頂点と次に見る隣の番号をスタックに積む。
    std::vector<int> it(n, 0), st;
    st.reserve(n);
    par[root] = -1;
    tin[root] = 0;
    pre.push_back(root);
    st.push_back(root);
    int timer = 1;
    while (!st.empty()) {
      const int v = st.back();
      if (it[v] < int(adj[v].size())) {
        const int to = adj[v][it[v]++];
        // 親へ戻る辺と、もう見た頂点 (多重辺) を飛ばす。
        if (par[to] != -2) continue;
        par[to] = v;
        depth[to] = depth[v] + 1;
        tin[to] = timer++;
        pre.push_back(to);
        st.push_back(to);
      } else {
        post.push_back(v);
        st.pop_back();
        if (par[v] != -1) subsize[par[v]] += subsize[v];
      }
    }
    for (int v = 0; v < n; ++v) {
      assert(par[v] != -2);  // 連結でない入力は前提の外
      tout[v] = tin[v] + subsize[v];
    }
  }

  // 深さをそろえてから 1 つずつ上がる素朴な lca。
  int lca(int u, int v) const {
    while (depth[u] > depth[v]) u = par[u];
    while (depth[v] > depth[u]) v = par[v];
    while (u != v) u = par[u], v = par[v];
    return u;
  }

  // 2 点の距離 (辺の数)。
  int dist(int u, int v) const { return depth[u] + depth[v] - 2 * depth[lca(u, v)]; }

  // u から v への道の頂点 (両端を含む)。並びは u から v の順。
  std::vector<int> path(int u, int v) const {
    const int a = lca(u, v);
    std::vector<int> res, tail;
    for (int x = u; x != a; x = par[x]) res.push_back(x);
    res.push_back(a);
    for (int x = v; x != a; x = par[x]) tail.push_back(x);
    res.insert(res.end(), tail.rbegin(), tail.rend());
    return res;
  }
};
