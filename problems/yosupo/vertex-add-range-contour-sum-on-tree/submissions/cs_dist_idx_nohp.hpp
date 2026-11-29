#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

// 重心分解。値の加算は点、問い合わせは「p からの距離が [l, r) の頂点の和」。
//
// cs_dist_idx.hpp と同じ算法で、配列の置き方だけを変えた版。距離をそのまま Fenwick 木の
// 添字にするので、区間の端は二分探索ではなく切り詰めで出る。記録は頂点ごとに固定幅で詰め、
// その重心の Fenwick の先頭と長さも記録に持つ。こちらは huge page を頼まず、
// std::vector にそのまま確保する。huge page の効き目を切り分けるための版。
//
// 計算量は構築 O(N log N)、クエリと加算が O(log^2 N)。

struct Solver {
  // 重心 1 つぶんの f と g の Fenwick の位置。fbase は添字 0 を空けた先頭。
  struct CInfo {
    int fbase, flen, gbase, glen;
  };
  // 頂点 1 つ、重心祖先 1 つぶんの記録。
  struct Rec {
    int cid;   // 重心 (cinfo の添字)
    int dist;  // dist(·, cid)。f の 0 起点の距離でもある。
    int gpos;  // g の 1 起点の添字 (= dist(·, 親の重心) + 1)。根の重心では 0。
  };

  int n, stride;
  std::vector<int> adj_start, adj_list;
  std::vector<int> rec_cnt;  // 頂点ごとの重心祖先の数
  std::vector<Rec> recs;     // n * stride
  std::vector<CInfo> cinfo;  // n
  std::vector<long long> fw;
  const std::vector<std::array<long long, 4>> &queries;
  std::vector<long long> ans;

  Solver(int n_, const std::vector<long long> &a, const std::vector<int> &eu,
         const std::vector<int> &ev,
         const std::vector<std::array<long long, 4>> &qs)
      : n(n_), queries(qs) {
    // 重心分解の深さは log2(n) + 1 以下なので、その分の枠を頂点ごとに取る。
    stride = 1;
    while ((1 << stride) < n) ++stride;
    ++stride;

    std::vector<int> cnt(n, 0);
    for (int i = 0; i + 1 < n; ++i) {
      ++cnt[eu[i]];
      ++cnt[ev[i]];
    }
    adj_start.assign(n + 1, 0);
    for (int i = 0; i < n; ++i) adj_start[i + 1] = adj_start[i] + cnt[i];
    adj_list.resize(adj_start[n]);
    {
      std::vector<int> cur(adj_start.begin(), adj_start.end() - 1);
      for (int i = 0; i + 1 < n; ++i) {
        adj_list[cur[eu[i]]++] = ev[i];
        adj_list[cur[ev[i]]++] = eu[i];
      }
    }

    rec_cnt.assign(n, 0);
    recs.assign(std::size_t(n) * stride, Rec{0, 0, 0});
    cinfo.assign(n, CInfo{0, 0, 0, 0});

    fw.reserve(std::size_t(n) * 40);
    build();
    std::vector<long long>(fw).swap(fw);

    // 初期値を入れる。計測区間の外なので、ここで足してよい。
    for (int u = 0; u < n; ++u)
      if (a[u] != 0) add_value(u, a[u]);

    int gets = 0;
    for (const auto &e : queries)
      if (e[0] != 0) ++gets;
    ans.reserve(gets);
  }

  // 重心分解。成分を (成分の根, 親の重心) の組で積む。
  void build() {
    std::vector<char> removed(n, 0);
    std::vector<int> par(n, -1), sz(n, 0), dist(n, 0), par2(n, -1), distc(n, 0);
    std::vector<int> comp, comp2;

    std::vector<std::pair<int, int>> stk;
    stk.push_back({0, -1});
    while (!stk.empty()) {
      const int r = stk.back().first, pc = stk.back().second;
      stk.pop_back();

      // 成分を集め、根 r からの距離も出す。親の重心からは r を経由するので +1 になる。
      comp.clear();
      comp.push_back(r);
      par[r] = -1;
      dist[r] = 0;
      int maxd = 0;
      for (std::size_t i = 0; i < comp.size(); ++i) {
        const int u = comp[i];
        for (int e = adj_start[u]; e < adj_start[u + 1]; ++e) {
          const int v = adj_list[e];
          if (removed[v] || v == par[u]) continue;
          par[v] = u;
          dist[v] = dist[u] + 1;
          if (dist[v] > maxd) maxd = dist[v];
          comp.push_back(v);
        }
      }
      const int total = (int)comp.size();

      // 部分木の大きさ。comp は親が先に並ぶので、逆順で足せる。
      for (int i = total - 1; i >= 0; --i) {
        const int u = comp[i];
        int s = 1;
        for (int e = adj_start[u]; e < adj_start[u + 1]; ++e) {
          const int v = adj_list[e];
          if (!removed[v] && par[v] == u) s += sz[v];
        }
        sz[u] = s;
      }

      // 重心。どの隣を切っても残りが半分以下になる頂点。
      int c = r;
      for (int i = 0; i < total; ++i) {
        const int u = comp[i];
        int mx = total - sz[u];
        for (int e = adj_start[u]; e < adj_start[u + 1]; ++e) {
          const int v = adj_list[e];
          if (!removed[v] && par[v] == u && sz[v] > mx) mx = sz[v];
        }
        if (mx * 2 <= total) {
          c = u;
          break;
        }
      }

      // c からの距離。ついでに c からの最大距離を出す。
      comp2.clear();
      comp2.push_back(c);
      par2[c] = -1;
      distc[c] = 0;
      int maxdc = 0;
      for (std::size_t i = 0; i < comp2.size(); ++i) {
        const int u = comp2[i];
        for (int e = adj_start[u]; e < adj_start[u + 1]; ++e) {
          const int v = adj_list[e];
          if (removed[v] || v == par2[u]) continue;
          par2[v] = u;
          distc[v] = distc[u] + 1;
          if (distc[v] > maxdc) maxdc = distc[v];
          comp2.push_back(v);
        }
      }

      // f の枠。距離 0..maxdc に 1 起点で対応する。
      CInfo ci;
      ci.fbase = (int)fw.size();
      ci.flen = maxdc + 1;
      fw.resize(fw.size() + ci.flen + 1);
      // g の枠。親の重心からの距離は dist + 1 で、最大 maxd + 1。1 起点なので長さは maxd + 2。
      if (pc >= 0) {
        ci.gbase = (int)fw.size();
        ci.glen = maxd + 2;
        fw.resize(fw.size() + ci.glen + 1);
      } else {
        ci.gbase = 0;
        ci.glen = 0;
      }
      cinfo[c] = ci;

      for (std::size_t i = 0; i < comp2.size(); ++i) {
        const int u = comp2[i];
        Rec &rc = recs[std::size_t(u) * stride + rec_cnt[u]++];
        rc.cid = c;
        rc.dist = distc[u];
        rc.gpos = (pc >= 0) ? dist[u] + 2 : 0;
      }

      removed[c] = 1;
      for (int e = adj_start[c]; e < adj_start[c + 1]; ++e) {
        const int v = adj_list[e];
        if (!removed[v]) stk.push_back({v, c});
      }
    }
  }

  // 区間 [base, base + len] の Fenwick 木の位置 pos (1 起点) に x を足す。
  void fen_add(int base, int len, int pos, long long x) {
    long long *d = fw.data() + base;
    for (int k = pos; k <= len; k += k & -k) d[k] += x;
  }

  // 距離 [0, k) の和。k は 0..len に切り詰めて呼ぶ。
  static long long fen_prefix(const long long *d, int k) {
    long long s = 0;
    for (; k > 0; k -= k & -k) s += d[k];
    return s;
  }

  void add_value(int p, long long x) {
    const Rec *rc = recs.data() + std::size_t(p) * stride;
    const int cnt = rec_cnt[p];
    for (int i = 0; i < cnt; ++i) {
      const CInfo &ci = cinfo[rc[i].cid];
      fen_add(ci.fbase, ci.flen, rc[i].dist + 1, x);
      if (i > 0) fen_add(ci.gbase, ci.glen, rc[i].gpos, x);
    }
  }

  long long range_sum(int p, int l, int r) const {
    const Rec *rc = recs.data() + std::size_t(p) * stride;
    const int cnt = rec_cnt[p];
    long long res = 0;
    for (int i = 0; i < cnt; ++i) {
      const int lo = l - rc[i].dist, hi = r - rc[i].dist;
      if (hi <= 0) continue;
      const CInfo &ci = cinfo[rc[i].cid];
      const int a0 = lo > 0 ? lo : 0, a1 = hi < ci.flen ? hi : ci.flen;
      if (a0 < a1) {
        const long long *d = fw.data() + ci.fbase;
        res += fen_prefix(d, a1) - fen_prefix(d, a0);
      }
      if (i + 1 < cnt) {
        const CInfo &cg = cinfo[rc[i + 1].cid];
        const int b0 = lo > 0 ? lo : 0, b1 = hi < cg.glen ? hi : cg.glen;
        if (b0 < b1) {
          const long long *d = fw.data() + cg.gbase;
          res -= fen_prefix(d, b1) - fen_prefix(d, b0);
        }
      }
    }
    return res;
  }

  void run() {
    ans.clear();
    ans.reserve(queries.size());
    for (const auto &e : queries) {
      if (e[0] == 0) {
        add_value((int)e[1], e[2]);
      } else {
        ans.push_back(range_sum((int)e[1], (int)e[2], (int)e[3]));
      }
    }
  }

  const std::vector<long long> &answers() const { return ans; }
};
