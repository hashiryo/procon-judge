// https://cses.fi/problemset/task/3355 (Sum of Four Squares)
//
// 提出は次を実装する。
//   vector<array<unsigned int, 4>> run(const vector<unsigned int>& ns);
//
// t (1 <= t <= 1000) 個の n (0 <= n <= 10^7、n の合計 <= 10^7) を受け、
// n = a^2 + b^2 + c^2 + d^2 を満たす非負整数の組を 1 つずつ返す。組は 1 つに決まらないので、
// チェッカが 4 数の平方の和を確かめる。例は 5 で 2 1 0 0、30 で 1 2 3 4。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<unsigned> ns(t);
  for (auto &x : ns) x = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<array<unsigned, 4>> r = run(ns);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(r.size() * 24);
  for (const auto &e : r) {
    for (int i = 0; i < 4; ++i) {
      char buf[16];
      char *p = put_u64(buf, e[i]);
      if (i) out += ' ';
      out.append(buf, p);
    }
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
