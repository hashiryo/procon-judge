// https://www.spoj.com/problems/REVADD/
//
// N = reverse(N1) + N1 = reverse(N2) + N2 となる正の整数 N1、N2 で、桁数が違うものがあるとき、N を特別な数という。
// 特別な数を小さい順に 5000 個、1 行に 1 つ出力する。入力はない (テストケースは空の 1 件)。
//
// 提出は次を実装する。
//   struct Solver {
//     void run();                           // ここだけ測る。
//     const vector<u64> &answer() const;    // 小さい順に 5000 個。
//   };
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/search.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  Solver sol;

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u64 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
