// 列 a_0..a_{n-1} (mod m、m は合成数でよい) を生む最短の線形漸化式 a_i = Σ_{j=1}^{d} c_j a_{i-j} を、
// 長さと法の形ごとに分けたケースで求める。各ケースの入力は「n m T seed」の 1 行で、ハーネスが seed から
// 長さ n の列を T 本作り (計測の外)、提出の run を T 回呼ぶ。q が奇数の列は次数 n/4 の漸化式で作り、
// 残りは乱数の列。計測は T 回の和、出力は答え (長さと係数) 全部の hash を 1 つ。
// 参照実装と提出は同じ算法 (Reeds–Sloane) を書いたものなので、答えはどれも同じ並びになる。
// 法の素因数はどれも小さい (参照実装の試し割りが軽いように)。
//
// 提出は次を実装する。
//   vector<u64> run(const vector<u64> &a, u64 m);  // c_1..c_d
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
  u64 m, seed;
  must_scan(scanf("%d %llu %d %llu", &n, &m, &t, &seed), 4);
  vector<vector<u64>> as(t, vector<u64>(n));
  for (int q = 0; q < t; ++q) {
    if (q & 1) {  // 次数 d = max(1, n/4) の漸化式の列
      const int d = max(1, n / 4);
      vector<u64> c(d);
      for (auto &x : c) x = sm_next(seed) % m;
      for (int i = 0; i < n; ++i) {
        if (i < d) as[q][i] = sm_next(seed) % m;
        else {
          u64 v = 0;
          for (int j = 1; j <= d; ++j) v = (v + (unsigned __int128)c[j - 1] * as[q][i - j]) % m;
          as[q][i] = v;
        }
      }
    } else
      for (auto &x : as[q]) x = sm_next(seed) % m;
  }
  vector<vector<u64>> cs(t);
  auto t0 = chrono::steady_clock::now();
  for (int q = 0; q < t; ++q) cs[q] = run(as[q], m);
  auto t1 = chrono::steady_clock::now();
  u64 h = 0;
  for (auto &c : cs) {
    h = h * 1000003 + c.size();
    for (u64 x : c) h = h * 0x100000001b3ull + x;
  }
  printf("%llu\n", h);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
