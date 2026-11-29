#pragma once
// 各辺を含む C4 の数。prep_split.hpp と同じ 2 回の走査 (2 歩の道を数える・辺に配る) だが、
// 重みがすべて 1 の単純グラフで頂点数が小さいときは、1 回目の「2 歩の道を数える」を
// 隣接の bitset の popcount で置き換える。c[x] = |N(x) ∩ N(v) ∩ [0,v)| は
// bitset の AND と popcount で O(N/64) で出るので、密なグラフでは
// 2 歩の道を 1 本ずつ歩くより大幅に安い。重み付きか頂点が多いときは同じ 2 回の走査に戻る。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  struct Ent {
    int to, w, eid;
  };

  int n = 0, m = 0, k = 0;
  std::vector<int> edge_class;
  std::vector<int> oh, ih;
  std::vector<Ent> outl, inl;
  std::vector<int> ptr;
  std::vector<long long> c, res;
  std::vector<int> tag;
  std::vector<long long> ans;
  // 単純グラフのときだけ使う。
  bool simple = false;
  int words = 0;
  std::vector<unsigned long long> nb;   // 頂点ごとの隣接の bitset (順位の番号で)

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
    k = (int)ca.size();
    simple = true;
    for (int i = 0; i < k; ++i)
      if (cw[i] != 1) simple = false;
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
    // bitset を使うか: 単純で、置ける大きさで、2 歩の道を歩くより popcount が安いとき。
    words = (n + 63) >> 6;
    if (simple && (long long)n * words * 8 <= (1LL << 26)) {
      long long walk = 0;   // 2 歩の道を歩く手間の見積り
      for (int w = 0; w < n; ++w) walk += (long long)(ih[w + 1] - ih[w] + oh[w + 1] - oh[w]) * (oh[w + 1] - oh[w]);
      // popcount は Σ_v (v/64) * v 語ぶん ≈ N^3/192。
      const long long popcnt_cost = (long long)n * n * n / 192;
      if (walk > 4 * popcnt_cost) {
        nb.assign((size_t)n * words, 0ULL);
        for (int v = 0; v < n; ++v) {
          unsigned long long *dst = nb.data() + (size_t)v * words;
          for (int j = ih[v]; j < ih[v + 1]; ++j) dst[inl[j].to >> 6] |= 1ULL << (inl[j].to & 63);
          for (int j = oh[v]; j < oh[v + 1]; ++j) dst[outl[j].to >> 6] |= 1ULL << (outl[j].to & 63);
        }
      } else {
        simple = false;
      }
    } else {
      simple = false;
    }
  }

  void run() {
    if (simple) {
      // 1 回目を popcount で、2 回目を 2 歩の道の走査で。
      const unsigned long long *bs = nb.data();
      for (int v = 0; v < n; ++v) {
        const int vb = ih[v], ve = ih[v + 1];
        if (ve - vb >= 2) {
          const int fullw = v >> 6, partb = v & 63;
          const unsigned long long lastmask = (partb == 0) ? 0ULL : ((1ULL << partb) - 1);
          const unsigned long long *bv = bs + (size_t)v * words;
          for (int x = 0; x < v; ++x) {
            const unsigned long long *bx = bs + (size_t)x * words;
            long long s = 0;
            for (int t = 0; t < fullw; ++t) s += __builtin_popcountll(bx[t] & bv[t]);
            if (partb) s += __builtin_popcountll(bx[fullw] & bv[fullw] & lastmask);
            c[x] = s;
          }
          for (int i = vb; i < ve; ++i) {
            const int w = inl[i].to;
            long long t = 0;
            for (int j = ih[w], je = ih[w + 1]; j < je; ++j) {
              const long long val = c[inl[j].to] - 1;
              t += val;
              res[inl[j].eid] += val;
            }
            for (int j = oh[w], je = oh[w] + ptr[w]; j < je; ++j) {
              const long long val = c[outl[j].to] - 1;
              t += val;
              res[outl[j].eid] += val;
            }
            res[inl[i].eid] += t;
          }
        }
        for (int i = vb; i < ve; ++i) ++ptr[inl[i].to];
      }
    } else {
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
    }
    ans.assign(m, 0);
    for (int e = 0; e < m; ++e) ans[e] = res[edge_class[e]];
  }

  const std::vector<long long> &answers() const { return ans; }
};
