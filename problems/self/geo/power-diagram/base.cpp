// パワーダイアグラムのセルの面積 (自作)。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<array<i64, 2>> &ps, const vector<i64> &ws, const array<i64, 4> &box);
//     void run();                                      // 計測区間の中
//     const std::vector<long double> &answer() const;  // 長さ N の各セルの面積 (隠れた点は 0)
//   };
// 入力は N、N 行の x y w、最後に箱の xmin ymin xmax ymax。箱は軸に平行な長方形で xmin < xmax、ymin < ymax。
// セル V_i = { x : |x - p_i|^2 - w_i <= |x - p_j|^2 - w_j (すべての j) } を箱で切った凸多角形の面積を
// 点の入力の順に N 行で出す。同じ点で同じ重みの点は添字の最小のものだけがセルを持ち、同じ点で重みが
// 違う点は重みの大きい方が持つ。セルの面積が 0 なら 0 を出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<array<i64, 2>> ps(n);
  vector<i64> ws(n);
  for (int i = 0; i < n; ++i) must_scan(scanf("%lld %lld %lld", &ps[i][0], &ps[i][1], &ws[i]), 3);
  array<i64, 4> box;
  must_scan(scanf("%lld %lld %lld %lld", &box[0], &box[1], &box[2], &box[3]), 4);

  Solver sol(ps, ws, box);

  const auto t0 = chrono::steady_clock::now();
  sol.run();
  const auto t1 = chrono::steady_clock::now();

  const auto &ans = sol.answer();
  string out;
  out.reserve((size_t)n * 24);
  char buf[64];
  for (int i = 0; i < n; ++i) {
    const long double a = (long double)ans[i];
    snprintf(buf, sizeof buf, "%.10Lf\n", a);
    out += buf;
  }
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
