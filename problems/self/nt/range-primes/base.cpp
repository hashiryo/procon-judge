// 区間の素数の列挙。自作の問題。
//
// 提出は次を実装する。
//   std::vector<unsigned long long> run(unsigned long long lo, unsigned long long hi);
//
// lo <= p <= hi の素数を小さい順に返す。0 <= lo <= hi < 2^64。
// ハーネスは組ごとに run を呼び、個数と、列のハッシュ (h = h * 1000003 + p を 2^64 で割った余り) を 1 行に出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  if (scanf("%d", &t) != 1) return 1;
  vector<array<unsigned long long, 2>> qs(t);
  for (auto &[lo, hi] : qs)
    if (scanf("%llu %llu", &lo, &hi) != 2) return 1;

  long long ns = 0;
  for (const auto &[lo, hi] : qs) {
    auto t0 = chrono::steady_clock::now();
    const vector<unsigned long long> r = run(lo, hi);
    auto t1 = chrono::steady_clock::now();
    ns += (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
    unsigned long long h = 0;
    for (unsigned long long p : r) h = h * 1000003 + p;
    printf("%zu %llu\n", r.size(), h);
  }
  report_metrics(ns);
}
