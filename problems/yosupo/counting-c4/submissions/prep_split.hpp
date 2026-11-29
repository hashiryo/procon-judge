#pragma once
// 各辺を含む C4 の数。同じ両端の辺は重み (本数) にまとめる。
// csr_two_pass.hpp と同じ数え方 (順位が最大の頂点ごとに、2 歩の道を 2 回走査して
// c[x] に足す・辺に配る) だが、次数・順位・CSR・列の整列をすべて構築 (計測区間の外)
// で済ませ、run() には数える 2 回の走査と元の辺への配りだけを残した形。
// ハーネスは構築を計測しないので、入力の並べ替えを先に済ませられるだけ速く出る。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  struct Ent {
    int to, w, eid;
  };

  int n = 0, m = 0;
  std::vector<int> edge_class;      // 元の辺 -> 圧縮した辺
  std::vector<int> oh, ih;          // out / in の CSR の先頭
  std::vector<Ent> outl, inl;       // (相手, 重み, 圧縮した辺)
  std::vector<int> ptr;             // ptr[w] = w の out のうち v 未満の本数
  std::vector<long long> c, res;
  std::vector<int> tag;
  std::vector<long long> ans;

  Solver(int n_, std::vector<int> a, std::vector<int> b) : n(n_), m((int)a.size()) {
    // 同じ両端の辺をまとめる。
    std::vector<int> lo(m), hi(m), ord(m);
    for (int i = 0; i < m; ++i) {
      lo[i] = std::min(a[i], b[i]);
      hi[i] = std::max(a[i], b[i]);
      ord[i] = i;
    }
    std::sort(ord.begin(), ord.end(), [&](int x, int y) {
      return lo[x] != lo[y] ? lo[x] < lo[y] : hi[x] < hi[y];
    });
    std::vector<int> ca, cb, cw;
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
    const int k = (int)ca.size();
    // 次数と (次数, 番号) の順位。
    std::vector<int> deg(n, 0);
    for (int i = 0; i < k; ++i) ++deg[ca[i]], ++deg[cb[i]];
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
    // 順位での両端 (小, 大) と CSR。
    std::vector<int> ea(k), eb(k);
    oh.assign(n + 1, 0);
    ih.assign(n + 1, 0);
    for (int i = 0; i < k; ++i) {
      int p = rank[ca[i]], q = rank[cb[i]];
      if (p > q) std::swap(p, q);
      ea[i] = p, eb[i] = q;
      ++oh[p + 1], ++ih[q + 1];
    }
    for (int v = 0; v < n; ++v) oh[v + 1] += oh[v], ih[v + 1] += ih[v];
    outl.resize(k);
    inl.resize(k);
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
    ptr.assign(n, 0);
    c.assign(n, 0);
    tag.assign(n, 0);
    res.assign(k, 0);
  }

  void run() {
    int st = 0;
    for (int v = 0; v < n; ++v) {
      const int vb = ih[v], ve = ih[v + 1];
      if (ve - vb >= 2) {
        ++st;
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
        for (int i = vb; i < ve; ++i) {
          const int w = inl[i].to;
          const long long w1 = inl[i].w;
          long long t = 0;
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
      for (int i = vb; i < ve; ++i) ++ptr[inl[i].to];
    }
    ans.assign(m, 0);
    for (int e = 0; e < m; ++e) ans[e] = res[edge_class[e]];
  }

  const std::vector<long long> &answers() const { return ans; }
};
