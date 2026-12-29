// https://www.spoj.com/problems/LUDIC1/
//
// Ludic 数は、2, 3, 4, ... の列から「先頭 L を取り、先頭から L 個おきに消す (L も消える)」を繰り返したときの L と、1。
// N 以下の Ludic 数の個数を求める。テストケースは T 個 (T <= 1000、1 <= N <= 10^9)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<u32> &ns);  // 計測区間の外。
//     void run();                     // ここだけ測る。
//     const vector<u32> &answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<u32> ns(t);
  for (auto &n : ns) must_scan(scanf("%u", &n), 1);

  Solver sol(ns);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u32 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
