// 手書きの HLD と、遅延の代入のセグメント木。パスへの代入は O(log^2 n) で、最後に印を根から配って
// 各頂点の値を出す。代入は新しい方が勝つので、印は (時刻, 値) の組にして、古い印で上書きしない。
#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <vector>

struct Solver {
  int n, sz_pow, lg;
  std::vector<int> st, to, par, dep, sub, hv, hd, pos, init;
  std::vector<int> tt, tv;  // セグメント木の印 (時刻, 値)。時刻 -1 は印なし
  int tick = 0;

  explicit Solver(int n_, const std::vector<std::array<int, 2>> &es, const std::vector<int> &init_)
      : n(n_), init(init_) {
    // 隣接の CSR
    st.assign(n + 1, 0);
    for (const auto &e : es) ++st[e[0] + 1], ++st[e[1] + 1];
    for (int i = 0; i < n; ++i) st[i + 1] += st[i];
    to.resize(2 * es.size());
    {
      std::vector<int> cur(st.begin(), st.end() - 1);
      for (const auto &e : es) to[cur[e[0]]++] = e[1], to[cur[e[1]]++] = e[0];
    }
    // 親と深さ (幅優先) と、子が親より後ろに並ぶ順
    par.assign(n, -2), dep.assign(n, 0);
    std::vector<int> que(n);
    int qh = 0, qt = 0;
    par[0] = -1, que[qt++] = 0;
    while (qh < qt) {
      const int u = que[qh++];
      for (int i = st[u]; i < st[u + 1]; ++i) {
        const int v = to[i];
        if (par[v] != -2) continue;
        par[v] = u, dep[v] = dep[u] + 1, que[qt++] = v;
      }
    }
    // 部分木の大きさと重い子
    sub.assign(n, 1), hv.assign(n, -1);
    for (int i = n - 1; i > 0; --i) {
      const int v = que[i], p = par[v];
      sub[p] += sub[v];
      if (hv[p] < 0 || sub[v] > sub[hv[p]]) hv[p] = v;
    }
    // 重い子を先に置く行きがけ順の位置。鎖は連続する。
    hd.assign(n, 0), pos.assign(n, 0);
    int cnt = 0;
    std::vector<std::pair<int, int>> stk{{0, 0}};
    while (!stk.empty()) {
      const auto [v0, h] = stk.back();
      stk.pop_back();
      for (int u = v0; u >= 0; u = hv[u]) {
        hd[u] = h, pos[u] = cnt++;
        for (int i = st[u]; i < st[u + 1]; ++i) {
          const int w = to[i];
          if (par[w] == u && w != hv[u]) stk.push_back({w, w});
        }
      }
    }
    lg = 0;
    while ((1 << lg) < n) ++lg;
    sz_pow = 1 << lg;
    tt.assign(2 * sz_pow, -1), tv.assign(2 * sz_pow, 0);
  }

  void push(int k) {
    if (tt[k] < 0) return;
    for (int c = 2 * k; c < 2 * k + 2; ++c)
      if (tt[c] < tt[k]) tt[c] = tt[k], tv[c] = tv[k];
    tt[k] = -1;
  }

  // [l, r) に (t, x) を代入する。
  void assign_range(int l, int r, int t, int x) {
    l += sz_pow, r += sz_pow;
    for (int i = lg; i >= 1; --i) {
      if (((l >> i) << i) != l) push(l >> i);
      if (((r >> i) << i) != r) push((r - 1) >> i);
    }
    for (int l2 = l, r2 = r; l2 < r2; l2 >>= 1, r2 >>= 1) {
      if (l2 & 1) tt[l2] = t, tv[l2] = x, ++l2;
      if (r2 & 1) --r2, tt[r2] = t, tv[r2] = x;
    }
  }

  void assign_path(int u, int v, int x) {
    const int t = tick++;
    while (hd[u] != hd[v]) {
      if (dep[hd[u]] < dep[hd[v]]) std::swap(u, v);
      assign_range(pos[hd[u]], pos[u] + 1, t, x);
      u = par[hd[u]];
    }
    if (dep[u] > dep[v]) std::swap(u, v);
    assign_range(pos[u], pos[v] + 1, t, x);
  }

  std::vector<int> answer() {
    for (int k = 1; k < sz_pow; ++k) push(k);
    std::vector<int> res(n);
    for (int v = 0; v < n; ++v) {
      const int k = sz_pow + pos[v];
      res[v] = tt[k] < 0 ? init[v] : tv[k];
    }
    return res;
  }
};
