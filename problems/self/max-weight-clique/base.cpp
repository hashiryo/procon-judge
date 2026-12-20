// 重み付き最大クリーク (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<int> solve(int n, const vector<array<int, 2>> &es, const vector<long long> &w);
//
// n 頂点の無向グラフの辺の並び es と、頂点ごとの重み w (0 以上) を受け、重みの和が最大のクリークを
// 1 つ返す。頂点は 0 から n-1。重みの和が最大のクリークは複数ありうるので、返す頂点の集合は 1 つに
// 決まらない。自己ループは無視し、多重辺は 1 本として扱う。
// ハーネスは計測区間のあとに、返した列の頂点が範囲内で重複せず、クリークであることを確かめる。
// 空の列もクリークとして扱う。どれかが破れていたら invalid を出す。通れば重みの和を 1 行に出す。
// 1 つの入力の形は
//   n m
//   u_0 v_0
//   ...
//   u_{m-1} v_{m-1}
//   w_0 ... w_{n-1}
// で、0 <= n <= 60、0 <= m <= n(n-1)/2、0 <= u_i, v_i < n、0 <= w_i <= 10^9。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  if (!(0 <= n && n <= 60 && 0 <= m && m <= n * (n - 1) / 2)) {
    fprintf(stderr, "input error: n = %d, m = %d\n", n, m);
    return 1;
  }
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) es[i] = {in.next_i32(), in.next_i32()};
  vector<long long> w(n);
  for (int i = 0; i < n; ++i) w[i] = in.next_int();
  for (const auto &e : es) {
    if (!(0 <= e[0] && e[0] < n && 0 <= e[1] && e[1] < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", e[0], e[1]);
      return 1;
    }
  }
  for (int i = 0; i < n; ++i) {
    if (!(0 <= w[i] && w[i] <= 1000000000LL)) {
      fprintf(stderr, "input error: weight %d = %lld out of range\n", i, w[i]);
      return 1;
    }
  }
  // n <= 60 なので、検証用の隣接は 1 語のビット列で足りる。
  vector<unsigned long long> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (u == v) continue;
    adj[u] |= 1ULL << v;
    adj[v] |= 1ULL << u;
  }

  auto t0 = chrono::steady_clock::now();
  vector<int> clique = solve(n, es, w);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  auto invalid = [&](const char *msg) {
    printf("invalid\n");
    fprintf(stderr, "invalid: %s\n", msg);
    report_metrics(ns);
    exit(0);
  };
  unsigned long long mask = 0;
  long long sum = 0;
  for (const int v : clique) {
    if (!(0 <= v && v < n)) invalid("vertex out of range");
    if ((mask >> v) & 1ULL) invalid("duplicate vertex");
    mask |= 1ULL << v;
    sum += w[v];
  }
  for (const int v : clique) {
    const unsigned long long others = mask & ~(1ULL << v);
    if ((others & ~adj[v]) != 0) invalid("not a clique");
  }

  printf("%lld\n", sum);
  report_metrics(ns);
  return 0;
}
