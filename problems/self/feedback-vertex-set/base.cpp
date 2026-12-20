// feedback vertex set の FPT (自作、大きさ k 以下の FVS、速さの測定用)。
//
// 提出は次を実装する。
//   std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k);
//
// n 頂点の無向グラフの辺の並び es と k を受け、大きさが k 以下の feedback vertex set の頂点の列を 1 つ返す
// (その頂点をすべて除くと残りのグラフがサイクルを持たなくなる頂点の集合)。そのような集合が無ければ std::nullopt。
// 頂点は 0 から n-1。自己ループは無視し、多重辺は 1 本として扱う。返す列の順は問わない。
// ハーネスは計測区間のあとに返した列を確かめ (番号の範囲、重複が無いこと、大きさが k 以下、その頂点を除いた
// 残りのグラフがサイクルを持たないこと)、正しければ頂点の数を、std::nullopt なら -1 を、正しくなければ invalid を
// 出力する。残りのグラフのサイクルの有無は、残った辺を重複なしに並べ、DSU で同じ成分どうしを結ぶ辺を探して
// 確かめる (自己ループは飛ばす)。
// 1 つの入力の形は
//   n m k
//   u_0 v_0
//   ...
//   u_{m-1} v_{m-1}
// で、0 <= n <= 100000、0 <= m <= 200000、0 <= k <= 12、0 <= u_i, v_i < n。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  const int k = in.next_i32();
  if (!(0 <= n && n <= 100000 && 0 <= m && m <= 200000 && 0 <= k && k <= 12)) {
    fprintf(stderr, "input error: n = %d, m = %d, k = %d\n", n, m, k);
    return 1;
  }
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) {
    const int u = in.next_i32();
    const int v = in.next_i32();
    if (!(0 <= u && u < n && 0 <= v && v < n)) {
      fprintf(stderr, "input error: edge %d has vertex %d %d out of range\n", i, u, v);
      return 1;
    }
    es[i] = {u, v};
  }

  auto t0 = chrono::steady_clock::now();
  auto res = solve(n, es, k);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  if (!res) {
    puts("-1");
  } else {
    bool ok = true;
    if ((int)res->size() > k) {
      ok = false;
      fprintf(stderr, "invalid: feedback vertex set size %d exceeds k = %d\n", (int)res->size(), k);
    }
    vector<char> chosen(n, 0);
    if (ok)
      for (int v : *res) {
        if (v < 0 || v >= n || chosen[v]) {
          ok = false;
          fprintf(stderr, "invalid: vertex %d is out of range or duplicated\n", v);
          break;
        }
        chosen[v] = 1;
      }
    if (ok) {
      // 残った辺を重複なしにして DSU でサイクルを探す。
      vector<pair<int, int>> uv;
      uv.reserve(m);
      for (const auto &e : es) {
        int u = e[0], v = e[1];
        if (u == v) continue;
        if (chosen[u] || chosen[v]) continue;
        if (u > v) swap(u, v);
        uv.push_back({u, v});
      }
      sort(uv.begin(), uv.end());
      uv.erase(unique(uv.begin(), uv.end()), uv.end());
      vector<int> par(n);
      for (int v = 0; v < n; ++v) par[v] = v;
      auto find = [&](int x) {
        while (par[x] != x) x = par[x] = par[par[x]];
        return x;
      };
      for (const auto &e : uv) {
        const int a = find(e.first), b = find(e.second);
        if (a == b) {
          ok = false;
          fprintf(stderr, "invalid: cycle remains (edge %d %d)\n", e.first, e.second);
          break;
        }
        par[a] = b;
      }
    }
    if (ok)
      printf("%d\n", (int)res->size());
    else
      puts("invalid");
  }
  report_metrics(ns);
  return 0;
}
