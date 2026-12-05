// 1 次関数の合成の区間の積 (静的な列、自作)。入力は gen.py の説明のとおり。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<Aff> &a);  // 前処理。計測区間の中。
//     Aff query(int l, int r);                // a[l]∘a[l+1]∘...∘a[r-1]。0 <= l < r <= N
//   };
//
// 前処理とクエリの両方を計測区間に入れる。比べたいのは前処理の重さとクエリの速さの兼ね合いで、前処理を外に出すと
// 表を大きく持つ実装ほど得をする (yosupo/staticrmq と同じ決め)。比べるのは、前計算 O(N log N) でクエリ O(1) の
// BlockDisjointSparseTable、前計算 O(N) でクエリ O(α(N)) の形、Sqrt Tree (前計算 O(N log log N)、クエリ O(1))、
// 普通のセグメント木。積は可換でも冪等でもないので、この形の問題が要る (yosupo の 2 問は可換か冪等)。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<Aff> a(n);
  for (auto &x : a) must_scan(scanf("%u %u", &x.a, &x.b), 2);
  vector<array<int, 2>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  vector<Aff> ans;
  ans.reserve(q);

  auto t0 = chrono::steady_clock::now();
  Solver s(a);
  for (auto &e : qs) ans.push_back(s.query(e[0], e[1]));
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(ans.size() * 22);
  char buf[48];
  for (auto &x : ans) {
    const int k = snprintf(buf, sizeof(buf), "%u %u\n", x.a, x.b);
    out.append(buf, k);
  }
  fwrite(out.data(), 1, out.size(), stdout);

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
