#pragma once
// 三角形の重みの和。各辺を (次数, 番号) の小さい方から大きい方へ向け、各三角形を
// 3 頂点のうち順位が最大の頂点 c の回で 1 回だけ数える。c に入る辺の相手 (下位の隣接) を
// 印し、c の下位隣接 a から出る辺の先 b が印されていれば a < b < c の三角形。
// 参照解の「印す・走査する・消す」の 3 回を、印 1 回と走査 1 回に減らした形。
// 作業量は Σ_a (a から出る辺の本数)^2 で、参照解の半分ほどになる。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  static constexpr long long mod = 998244353;

  int n = 0;
  std::vector<int> x;                     // 順位に並べ替えたあとの頂点の値
  std::vector<int> in_head, in_list;      // in(c): c へ入る辺の相手 (下位の隣接)
  std::vector<int> out_head, out_list;    // out(a): a から出る辺の先 (上位の隣接)
  std::vector<int> out_val;               // out_list と同じ並びの相手の値
  long long ans = 0;

  Solver(int n_, std::vector<int> x_, std::vector<int> u, std::vector<int> v)
      : n(n_) {
    const int m = (int)u.size();
    std::vector<int> deg(n, 0);
    for (int i = 0; i < m; ++i) ++deg[u[i]], ++deg[v[i]];
    std::vector<int> ord(n);
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int p, int q) {
      return deg[p] != deg[q] ? deg[p] < deg[q] : p < q;
    });
    std::vector<int> rank(n);
    for (int i = 0; i < n; ++i) rank[ord[i]] = i;
    x.resize(n);
    for (int i = 0; i < n; ++i) x[i] = x_[ord[i]];
    // 向きを付けた辺を (小, 大) の順に並べ、in と out の CSR を組む。
    // 辺を (小, 大) で先に並べておくと、どちらの CSR も行き先の昇順に詰まる。
    std::vector<int> ea(m), eb(m), ord2(m);
    for (int i = 0; i < m; ++i) {
      int p = rank[u[i]], q = rank[v[i]];
      if (p > q) std::swap(p, q);
      ea[i] = p, eb[i] = q, ord2[i] = i;
    }
    std::sort(ord2.begin(), ord2.end(), [&](int p, int q) {
      return ea[p] != ea[q] ? ea[p] < ea[q] : eb[p] < eb[q];
    });
    out_head.assign(n + 1, 0);
    in_head.assign(n + 1, 0);
    for (int i = 0; i < m; ++i) ++out_head[ea[i] + 1], ++in_head[eb[i] + 1];
    for (int i = 0; i < n; ++i) out_head[i + 1] += out_head[i], in_head[i + 1] += in_head[i];
    out_list.resize(m);
    out_val.resize(m);
    in_list.resize(m);
    std::vector<int> op(out_head.begin(), out_head.end() - 1);
    std::vector<int> ip(in_head.begin(), in_head.end() - 1);
    for (int t = 0; t < m; ++t) {
      const int i = ord2[t];
      out_list[op[ea[i]]] = eb[i];
      out_val[op[ea[i]]++] = x[eb[i]];
      in_list[ip[eb[i]]++] = ea[i];
    }
  }

  void run() {
    ans = 0;
    std::vector<unsigned int> mark(n, 0);
    unsigned int st = 0;
    for (int c = 0; c < n; ++c) {
      const int ih = in_head[c], ie = in_head[c + 1];
      if (ih == ie) continue;
      ++st;
      for (int i = ih; i < ie; ++i) mark[in_list[i]] = st;
      const long long xc = x[c];
      long long acc = 0;
      for (int i = ih; i < ie; ++i) {
        const int a = in_list[i];
        unsigned long long s = 0;
        for (int j = out_head[a], je = out_head[a + 1]; j < je; ++j) {
          const unsigned long long hit = (mark[out_list[j]] == st);
          s += (unsigned long long)out_val[j] & (0ULL - hit);
        }
        if (s) acc += (long long)x[a] * xc % mod * (long long)(s % mod) % mod;
      }
      ans = (ans + acc) % mod;
    }
  }

  long long answer() const { return ans; }
};
