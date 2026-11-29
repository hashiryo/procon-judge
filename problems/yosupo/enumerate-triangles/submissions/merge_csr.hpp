#pragma once
// 三角形の重みの和。参照解と同じく辺を (次数, 番号) の小さい方から大きい方へ向けるが、
// 共通の行き先を印の配列ではなく、昇順に並べた 2 本の行き先の列の併合で作る。
// 辺 (a,b) の共通の行き先 c が三角形 a < b < c に対応し、1 つの三角形は
// 最も小さい 2 頂点を結ぶ辺の回で 1 回だけ見つかる。
// 併合は分岐を消して書く (大小の比較をそのまま進む量にする)。
// 作業量は Σ_(辺) (|out(a)| + |out(b)|)。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  static constexpr long long mod = 998244353;

  int n = 0;
  std::vector<int> x;                    // 順位に並べ替えたあとの頂点の値
  std::vector<int> rank;
  std::vector<int> out_head, out_list;   // out(a): a から出る辺の先 (昇順)
  std::vector<int> out_val;              // out_list と同じ並びの相手の値
  std::vector<int> uu, vv;               // 元の辺 (順位に直したもの)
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
    rank.resize(n);
    for (int i = 0; i < n; ++i) rank[ord[i]] = i;
    x.resize(n);
    for (int i = 0; i < n; ++i) x[i] = x_[ord[i]];
    uu.resize(m);
    vv.resize(m);
    std::vector<int> ord2(m);
    for (int i = 0; i < m; ++i) {
      int p = rank[u[i]], q = rank[v[i]];
      if (p > q) std::swap(p, q);
      uu[i] = p, vv[i] = q, ord2[i] = i;
    }
    std::sort(ord2.begin(), ord2.end(), [&](int p, int q) {
      return uu[p] != uu[q] ? uu[p] < uu[q] : vv[p] < vv[q];
    });
    out_head.assign(n + 1, 0);
    for (int i = 0; i < m; ++i) ++out_head[uu[i] + 1];
    for (int i = 0; i < n; ++i) out_head[i + 1] += out_head[i];
    out_list.resize(m);
    out_val.resize(m);
    std::vector<int> op(out_head.begin(), out_head.end() - 1);
    for (int t = 0; t < m; ++t) {
      const int i = ord2[t];
      out_list[op[uu[i]]] = vv[i];
      out_val[op[uu[i]]++] = x[vv[i]];
    }
  }

  void run() {
    const int m = (int)uu.size();
    const int *ob = out_head.data(), *ol = out_list.data(), *ov = out_val.data();
    const int *xv = x.data();
    long long acc = 0;
    for (int i = 0; i < m; ++i) {
      const int a = uu[i], b = vv[i];
      const int *pa = ol + ob[a], *pae = ol + ob[a + 1];
      const int *pb = ol + ob[b], *pbe = ol + ob[b + 1];
      const int *va = ov + ob[a];
      unsigned long long s = 0;
      while (pa < pae && pb < pbe) {
        const int ca = *pa, cb = *pb;
        // 等しいときだけ値を足し、小さい方 (等しければ両方) を進める。
        const int adva = (ca <= cb), advb = (cb <= ca);
        s += (unsigned long long)*va & (0ULL - (unsigned long long)(ca == cb));
        pa += adva, va += adva;
        pb += advb;
      }
      if (s) acc += (long long)xv[a] * xv[b] % mod * (long long)(s % mod) % mod;
    }
    ans = acc % mod;
  }

  long long answer() const { return ans; }
};
