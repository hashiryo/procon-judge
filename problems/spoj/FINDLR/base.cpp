// https://www.spoj.com/problems/FINDLR/
//
// 長さ K (1 <= K <= 50) の整数係数の線形漸化式 a_n = Σ_{i=1}^{K} c_i a_{n-i} (n >= K) を満たす列がある。
// 最初の 2K 項を法 M (1 <= M < 2^31、素数とは限らない) で与えるので、a_{2K} mod M を求める。テストケースは T (<= 4000) 個。
//
// 提出は次を実装する。
//   struct Case {
//     u32 m;          // 法 M
//     vector<u32> a;  // 2K 項 (0 以上 M 未満)
//   };
//   struct Solver {
//     Solver(const vector<Case> &cases);  // 計測区間の外。
//     void run();                         // ここだけ測る。
//     const vector<u32> &answer() const;  // 各テストケースの a_{2K} mod M。
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

struct Case {
  u32 m;
  vector<u32> a;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<Case> cases(t);
  for (auto &c : cases) {
    int k;
    must_scan(scanf("%d %u", &k, &c.m), 2);
    c.a.resize(2 * k);
    for (auto &x : c.a) must_scan(scanf("%u", &x), 1);
  }

  Solver sol(cases);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u32 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
