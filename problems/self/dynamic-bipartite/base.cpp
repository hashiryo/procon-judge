// 全動的二部判定 (オフライン)。n 頂点で、次の形の操作を q 個受ける。
//   0 u v : 辺 (u, v) を足す。平行辺と自己ループもよい
//   1 u v : 生きている辺 (u, v) のうち、最後に link したものを消す
//   2     : その時点でグラフ全体が二部グラフかを問う
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n);
//     vector<char> run(const vector<array<long long, 3>> &ops);  // ここだけ測る
//   };
//   ops は (種類, a, b)。種類 0 と 1 は (a, b) = (u, v)、種類 2 は a = b = 0。頂点は 0 始まり。
//   run は種類 2 の答えを操作の順に返す (二部なら 1、そうでなければ 0)。
// 操作の列は計測区間の中でまとめて渡す (口がオフラインなので、先に全部読む形にする)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<array<long long, 3>> ops(q);
  for (auto &e : ops) {
    must_scan(scanf("%lld", &e[0]), 1);
    if (e[0] == 0 || e[0] == 1) must_scan(scanf("%lld %lld", &e[1], &e[2]), 2), --e[1], --e[2];
    else e[1] = e[2] = 0;
  }

  Solver sol(n);

  auto t0 = chrono::steady_clock::now();
  vector<char> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(ans.size() * 4);
  for (char a : ans) out += a ? "Yes\n" : "No\n";
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
