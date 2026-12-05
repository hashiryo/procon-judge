// https://yukicoder.me/problems/no/1774
//
// No.1773 Love Triangle と同じ設定で、k = 1, ..., M の各 k について、大三角 T_1, ..., T_k だけを使えるときの
// 答えを求める (M 行に出力する)。条件は 1773 と同じで、選んだ大三角の 3 辺の作るグラフの単純閉路が大三角だけ。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 3>> &tri);  // 計測区間の外。tri[i] = {u, v, w} で 0 <= u < v < w < n。
//     void run();                                      // ここだけ測る。
//     const vector<int> &answer() const;               // ans[i] は k = i + 1 の答え。
//   };
//
// 大三角 (u, v, w) を、辺 (u, v) と (v, w) のベクトル e_u - e_v、e_v - e_w の組にする (1773 と同じ)。
// 前置きごとの答えは、交代行列 M = sum x_i (a_i b_i^T - b_i a_i^T) の rank / 2 を組ごとに更新して求める。
// テストデータは yukicoder の公式のもの (95 ケース)。
#include "pj.hpp"
#include <algorithm>

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 3>> tri(m);
  for (auto &t : tri) {
    int u, v, w;
    must_scan(scanf("%d %d %d", &u, &v, &w), 3);
    t = {u - 1, v - 1, w - 1};
  }

  Solver sol(n, tri);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const vector<int> &ans = sol.answer();
  string out;
  bool ok = ans.size() == size_t(m);
  for (int i = 0; i < m && ok; ++i) {
    // 答えは k 以下で、グラフの森の要素数 n - 1 を 2 で割った以下。前の答えより小さくならない。
    const int hi = min<int>(i + 1, (n - 1) / 2);
    if (ans[i] < 0 || ans[i] > hi || (i && ans[i] < ans[i - 1])) ok = false;
    if (ok) out += to_string(ans[i]) + '\n';
  }
  if (!ok) out = "invalid\n";
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
