// 【模板】线段树分治 / 二分图 (洛谷 P5787)
//
// n 頂点のグラフに、時刻 l に現れて時刻 r に消える m 本の辺がある。時刻 0 から k - 1 までの各時刻で、
// グラフ全体が二部グラフかを 1 行ずつ答える。自己ループと平行辺もありうる (問題文の hack testdata の注記)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int k);
//     vector<char> run(const vector<array<long long, 4>> &es);  // (u, v, l, r)。頂点は 0 始まり。ここだけ測る
//   };
//   run は、辺 (u, v) が l <= t < r の間だけ生きているとして、時刻 0 から k - 1 の各時刻でグラフ全体が
//   二部なら 1、そうでなければ 0 を、時刻の順に返す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m, k;
  must_scan(scanf("%d %d %d", &n, &m, &k), 3);
  vector<array<long long, 4>> es(m);
  for (auto &e : es) {
    must_scan(scanf("%lld %lld %lld %lld", &e[0], &e[1], &e[2], &e[3]), 4);
    --e[0], --e[1];
  }

  Solver sol(n, k);

  auto t0 = chrono::steady_clock::now();
  vector<char> ans = sol.run(es);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(ans.size() * 4);
  for (char a : ans) out += a ? "Yes\n" : "No\n";
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
