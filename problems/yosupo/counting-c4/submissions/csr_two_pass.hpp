#pragma once
// 各辺を含む C4 の数。同じ両端の辺は重み (本数) にまとめ、単純グラフにしてから数え、
// 圧縮した辺の答えを元の辺に配る。
//
// 数え方: 頂点を (次数, 番号) の小さい順に並べ、各 C4 を「4 頂点のうち順位が最大の
// 頂点 v」の回で 1 回だけ数える。v から出る 2 歩の道 v->w->x を 2 回走査し、
// 1 回目で c[x] = Σ_w (v-w と w-x の重みの積) を作り、2 回目で w を通る分を引いた値を
// 辺 (v,w) と (w,x) に配る。c[x] には世代の印を付けるので、走査のたびに 0 に戻さない。
// 参照解の 3 回の走査 (足す・配る・消す) を 2 回に減らし、隣接を CSR で連続に置いた。
// 計算量 O(N + M sqrt(M))。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  struct Ent {
    int to, w, eid;
  };

  int n = 0, m = 0;
  std::vector<int> ca, cb, cw;   // 圧縮した辺の両端 (元の番号) と重み
  std::vector<int> edge_class;   // 元の辺 -> 圧縮した辺
  std::vector<long long> ans;

  Solver(int n_, std::vector<int> a, std::vector<int> b) : n(n_), m((int)a.size()) {
    std::vector<int> lo(m), hi(m), ord(m);
    for (int i = 0; i < m; ++i) {
      lo[i] = std::min(a[i], b[i]);
      hi[i] = std::max(a[i], b[i]);
      ord[i] = i;
    }
    std::sort(ord.begin(), ord.end(), [&](int x, int y) {
      return lo[x] != lo[y] ? lo[x] < lo[y] : hi[x] < hi[y];
    });
    edge_class.assign(m, 0);
    for (int i = 0; i < m; ++i) {
      const int e = ord[i];
      if (ca.empty() || ca.back() != lo[e] || cb.back() != hi[e]) {
        ca.push_back(lo[e]);
        cb.push_back(hi[e]);
        cw.push_back(0);
      }
      ++cw.back();
      edge_class[e] = (int)ca.size() - 1;
    }
  }

  void run() {
    const int k = (int)ca.size();
    std::vector<int> deg(n, 0);
    for (int i = 0; i < k; ++i) ++deg[ca[i]], ++deg[cb[i]];
    // (次数, 番号) の順位を計数ソートで作る。同じ次数は番号の昇順。
    int mx = 0;
    for (int v = 0; v < n; ++v)
      if (deg[v] > mx) mx = deg[v];
    std::vector<int> bkt(mx + 1, 0);
    for (int v = 0; v < n; ++v) ++bkt[deg[v]];
    for (int d = 0, s = 0; d <= mx; ++d) {
      const int t = bkt[d];
      bkt[d] = s;
      s += t;
    }
    std::vector<int> rank(n);
    for (int v = 0; v < n; ++v) rank[v] = bkt[deg[v]]++;
    // 順位での辺の両端 (小, 大) と、out / in の CSR。
    std::vector<int> ea(k), eb(k);
    std::vector<int> oh(n + 1, 0), ih(n + 1, 0);
    for (int i = 0; i < k; ++i) {
      int p = rank[ca[i]], q = rank[cb[i]];
      if (p > q) std::swap(p, q);
      ea[i] = p, eb[i] = q;
      ++oh[p + 1], ++ih[q + 1];
    }
    for (int v = 0; v < n; ++v) oh[v + 1] += oh[v], ih[v + 1] += ih[v];
    std::vector<Ent> outl(k), inl(k);
    {
      std::vector<int> op(oh.begin(), oh.end() - 1), ip(ih.begin(), ih.end() - 1);
      for (int i = 0; i < k; ++i) {
        outl[op[ea[i]]++] = Ent{eb[i], cw[i], i};
        inl[ip[eb[i]]++] = Ent{ea[i], cw[i], i};
      }
    }
    // out の列を to の昇順に。短い列は挿入ソート。
    for (int v = 0; v < n; ++v) {
      Ent *p = outl.data() + oh[v];
      const int len = oh[v + 1] - oh[v];
      if (len <= 8) {
        for (int i = 1; i < len; ++i) {
          const Ent t = p[i];
          int j = i - 1;
          while (j >= 0 && p[j].to > t.to) p[j + 1] = p[j], --j;
          p[j + 1] = t;
        }
      } else {
        std::sort(p, p + len, [](const Ent &s, const Ent &t) { return s.to < t.to; });
      }
    }
    // 2 歩の道の 2 回の走査。
    std::vector<long long> c(n, 0), res(k, 0);
    std::vector<int> tag(n, 0), ptr(n, 0);
    int st = 0;
    for (int v = 0; v < n; ++v) {
      const int vb = ih[v], ve = ih[v + 1];
      if (ve - vb >= 2) {
        ++st;
        // 1 回目: c[x] に道の重みの積を足す。x は v より下の頂点だけ。
        for (int i = vb; i < ve; ++i) {
          const int w = inl[i].to;
          const long long w1 = inl[i].w;
          for (int j = ih[w], je = ih[w + 1]; j < je; ++j) {
            const int x = inl[j].to;
            const long long p = w1 * inl[j].w;
            if (tag[x] != st) tag[x] = st, c[x] = p;
            else c[x] += p;
          }
          for (int j = oh[w], je = oh[w] + ptr[w]; j < je; ++j) {
            const int x = outl[j].to;
            const long long p = w1 * outl[j].w;
            if (tag[x] != st) tag[x] = st, c[x] = p;
            else c[x] += p;
          }
        }
        // 2 回目: w を通る分を引いて辺に配る。
        for (int i = vb; i < ve; ++i) {
          const int w = inl[i].to;
          const long long w1 = inl[i].w;
          long long t = 0;   // 辺 (v,w) への寄与
          for (int j = ih[w], je = ih[w + 1]; j < je; ++j) {
            const int x = inl[j].to;
            const long long w2 = inl[j].w;
            const long long val = c[x] - w1 * w2;
            t += val * w2;
            res[inl[j].eid] += val * w1;
          }
          for (int j = oh[w], je = oh[w] + ptr[w]; j < je; ++j) {
            const int x = outl[j].to;
            const long long w2 = outl[j].w;
            const long long val = c[x] - w1 * w2;
            t += val * w2;
            res[outl[j].eid] += val * w1;
          }
          res[inl[i].eid] += t;
        }
      }
      // v を通ったので、v を out に持つ頂点の「v 未満の out 本数」が 1 増える。
      for (int i = vb; i < ve; ++i) ++ptr[inl[i].to];
    }
    ans.assign(m, 0);
    for (int e = 0; e < m; ++e) ans[e] = res[edge_class[e]];
  }

  const std::vector<long long> &answers() const { return ans; }
};
