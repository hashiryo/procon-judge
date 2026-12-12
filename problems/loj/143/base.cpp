// https://loj.ac/p/143 (「质数判定」)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& xs);
//
// 入力は個数を持たず、1 行に 1 個の x が入力の終わりまで並ぶ (行数 <= 10^5、
// 1 <= x <= 10^18)。run は x が素数なら 1、そうでなければ 0 を順に返す。ハーネスが 1 を Y、
// 0 を N として 1 行ずつ書く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  vector<u64> xs;
  for (u64 x; scanf("%llu", &x) == 1;) xs.push_back(x);

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(xs);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(r.size() * 2);
  for (auto b : r) out += b ? "Y\n" : "N\n";
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
