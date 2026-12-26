// 1 次関数の合成の区間の積を、問いをまとめて受けて答える形 (静的な列、自作)。入力は gen.py の説明のとおり。
// self-range-product-affine と同じ入力で、問いを 1 つずつではなく計測区間の中でまとめて渡す。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<Aff> &a, const vector<pair<int, int>> &qs);  // 覚えるだけ。計算しない
//     void run();                         // 前処理と問いをまとめて、ここで行う
//     const vector<Aff> &answer() const;  // 問いの順に Q 個
//   };
//
// 前処理と問いの両方を計測区間に入れる。比べたいのは前処理の重さと問いの速さの兼ね合いで、前処理を外に出すと
// 表を大きく持つ実装ほど得をする (yosupo/staticrmq と同じ決め)。比べるのは、問いをまとめて受ける分割統治
// (old-neo-offline-range-product.hpp)、BlockDisjointSparseTable、StaticRangeProduct、普通のセグメント木。
// 積は可換でも冪等でもない。
//
// seed ごとの中身は gen.py の docstring のとおり (self-range-product-affine と同じ)。
#include <utility>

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
  vector<pair<int, int>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d", &e.first, &e.second), 2);

  Solver s(n, a, qs);

  auto t0 = chrono::steady_clock::now();
  s.run();
  auto t1 = chrono::steady_clock::now();

  const vector<Aff> &ans = s.answer();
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
