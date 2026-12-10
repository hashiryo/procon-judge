// https://atcoder.jp/contests/arc062/tasks/arc062_d
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int k, const vector<array<int, 2>> &edges);  // 頂点は 0 始まり、edges は無向辺の列、k は色の数。
//                                                                // edges を覚えるだけにする。edges は Solver より長く生きる
//     void run();                        // block-cut 木と塊ごとの辺を組み、塊ごとの塗り方の数を掛ける。ここだけ測る。
//     long long answer() const;          // 塗り方の同値類の数 (mod 1e9+7)
//   };
//
// 隣接の組み立てと作業領域の確保も run() の中に置く (yosupo-biconnected-components と同じ)。
// answer() は計測区間の外で呼ぶ。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m, k;
  must_scan(scanf("%d %d %d", &n, &m, &k), 3);
  vector<array<int, 2>> edges(m);
  for (auto &e : edges) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }

  Solver s(n, k, edges);

  auto t0 = chrono::steady_clock::now();
  s.run();
  auto t1 = chrono::steady_clock::now();

  string out = to_string(s.answer());
  out += '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
