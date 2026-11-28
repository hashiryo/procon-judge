#pragma once
#include <algorithm>
#include <cassert>

#include "pj.hpp"

// 最大基数探索 (MCS) で完全除去順序 (PEO) を試す。弦グラフでなければ、MCS の証人
// (x, z, y) から x と N(x)\{z} を避けた最短経路を作り、z..y-x の誘導閉路を返す。
// 公式解 (graph/chordal_graph_recognition/sol/correct.cpp) と同じ形で、
// MCS の選択を遅延バケット (重みごとの vector、選択済みを捨てる) で行う O(N+M) の版。
// 隣接は CSR に持つ。vector<vector<int>> のままより全ケースで 1.6 倍ほど速い (CI の x64-gcc、n = m = 2e5)。
struct Solver {
  int n;
  vector<array<int, 2>> edges;
  vector<int> st, to;  // CSR (各頂点の隣接は昇順)
  vector<int> ord;     // MCS の選択順 (先に選ばれた方が前)
  vector<int> peo;     // ord の逆。弦グラフのときの PEO
  vector<int> cyc;     // 弦グラフでないときの誘導閉路
  bool is_chordal = true;

  Solver(int n_, const vector<array<int, 2>> &e) : n(n_), edges(e) {}

  bool adjacent(int u, int v) const { return binary_search(to.begin() + st[u], to.begin() + st[u + 1], v); }

  void run() {
    st.assign(n + 1, 0);
    to.resize(2 * edges.size());
    for (auto &e : edges) ++st[e[0] + 1], ++st[e[1] + 1];
    for (int i = 0; i < n; ++i) st[i + 1] += st[i];
    {
      vector<int> p(st.begin(), st.end() - 1);
      for (auto &e : edges) to[p[e[0]]++] = e[1], to[p[e[1]]++] = e[0];
    }
    for (int i = 0; i < n; ++i) sort(to.begin() + st[i], to.begin() + st[i + 1]);

    // 遅延バケットの MCS。重み w のバケットから選ぶ。選択済みの頂点は取り出しで捨てる。
    vector<int> weight(n, 0), pos(n, -1);
    vector<vector<int>> buc(n);
    buc[0].reserve(n);
    for (int i = 0; i < n; ++i) buc[0].push_back(i);
    ord.reserve(n);
    int maxw = 0;
    for (int i = 0; i < n; ++i) {
      int x = -1;
      while (true) {
        while (maxw >= 0 && buc[maxw].empty()) --maxw;
        if (maxw < 0) break;
        x = buc[maxw].back(), buc[maxw].pop_back();
        if (pos[x] == -1) break;
      }
      pos[x] = i;
      ord.push_back(x);
      for (int k = st[x]; k < st[x + 1]; ++k) {
        const int y = to[k];
        if (pos[y] != -1) continue;
        if (++weight[y] > maxw) maxw = weight[y];
        buc[weight[y]].push_back(y);
      }
    }

    // 各 x について、x より前に選ばれた隣接のうち最も遅いもの z を取り、
    // z より前の隣接 y が z に隣接していなければ証人になる。
    for (int x : ord) {
      int prev_pos = -1;
      for (int k = st[x]; k < st[x + 1]; ++k) {
        const int y = to[k];
        if (pos[y] < pos[x] && pos[y] > prev_pos) prev_pos = pos[y];
      }
      if (prev_pos == -1) continue;
      const int z = ord[prev_pos];
      for (int k = st[x]; k < st[x + 1]; ++k) {
        const int y = to[k];
        if (pos[y] < pos[z] && !adjacent(z, y)) {
          build_cycle(x, y, z);
          is_chordal = false;
          return;
        }
      }
    }
    peo.assign(ord.rbegin(), ord.rend());
  }

  // x と N(x)\{z} を避けて y から z へ幅優先。見つけた道 z..y に y-x を足す。
  void build_cycle(int x, int y, int z) {
    vector<char> banned(n, 0);
    banned[x] = 1;
    for (int k = st[x]; k < st[x + 1]; ++k)
      if (const int v = to[k]; v != z) banned[v] = 1;
    vector<int> from(n, -1), que;
    que.reserve(n);
    from[y] = y;
    que.push_back(y);
    for (size_t head = 0; head < que.size(); ++head) {
      const int u = que[head];
      if (u == z) break;
      for (int k = st[u]; k < st[u + 1]; ++k) {
        const int v = to[k];
        if (banned[v] || from[v] >= 0) continue;
        from[v] = u;
        que.push_back(v);
      }
    }
    assert(from[z] >= 0);
    cyc.clear();
    for (int u = z; u != y; u = from[u]) cyc.push_back(u);
    cyc.push_back(y);
    cyc.push_back(x);
  }

  bool chordal() const { return is_chordal; }
  const vector<int> &order() const { return peo; }
  const vector<int> &cycle() const { return cyc; }
};
