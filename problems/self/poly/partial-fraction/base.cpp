// f(x) / Π (1 - a_i x) = Σ c_i / (1 - a_i x) の c を、大きさごとに分けたケースで求める (mod 998244353)。
// 各ケースの入力は「n T seed」の 1 行で、ハーネスが seed から (f, a) の組を T 個作り (計測の外)、
// 提出の run を T 回呼ぶ。a_i は相異なり 0 でない (base + i + 1)。q が奇数の組は deg f = n - 1、
// 残りは deg f が乱数。計測は T 回の和、出力は答え全部の hash を 1 つ。
//
// 提出は次を実装する。
//   vector<u32> run(const vector<u32> &f, const vector<u32> &a);  // c_i を i の順に
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
inline u64 sm_next(u64 &s) {
  u64 z = (s += 0x9e3779b97f4a7c15ull);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}
signed main() {
  int n, t;
  u64 seed;
  must_scan(scanf("%d %d %llu", &n, &t, &seed), 3);
  constexpr u64 M = 998244353;
  vector<vector<u32>> fs(t), as(t, vector<u32>(n));
  for (int q = 0; q < t; ++q) {
    const int len = (q & 1) || n == 0 ? n : int(sm_next(seed) % (n + 1));
    fs[q].resize(len);
    for (auto &x : fs[q]) x = u32(sm_next(seed) % M);
    const u64 base = sm_next(seed) % (M - n - 2);
    for (int i = 0; i < n; ++i) as[q][i] = u32(base + i + 1);
  }
  vector<vector<u32>> cs(t);
  auto t0 = chrono::steady_clock::now();
  for (int q = 0; q < t; ++q) cs[q] = run(fs[q], as[q]);
  auto t1 = chrono::steady_clock::now();
  u64 h = 0;
  for (auto &c : cs) {
    h = h * 1000003 + c.size();
    for (u32 x : c) h = h * 0x100000001b3ull + x;
  }
  printf("%llu\n", h);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
