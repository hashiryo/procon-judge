// https://yukicoder.me/problems/no/2362 (Inversion Number of Mod of Linear)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<array<unsigned long long, 4>>& qs);
//
// T 件の (N, M, X, Y) (1 <= T <= 10^4、1 <= N, M <= 10^9、0 <= X, Y < M) を受け、
// A_i = (i X + Y) mod M (i = 0..N-1) の転倒数を順に返す。例は (5, 7, 2, 2) で 5、
// (4, 5, 3, 2) で 3。入力は 1 行目に T、続く T 行に N M X Y。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<u64, 4>> qs(t);
  for (auto &e : qs)
    for (auto &x : e) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
