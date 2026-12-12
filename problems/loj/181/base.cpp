// https://loj.ac/p/181 (「二项式系数」)
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(int mod);                 // 法だけを受ける。構築。計測区間の外。
//     void build();                             // 前計算。計測区間の中。
//     int query(long long n, long long m) const;  // C(n, m) mod mod。計測区間の中。
//   };
//
// 入力は 1 行目に T と法 M、続く T 行に (n, m)。C(n, m) mod M を 1 行ずつ出す。
// 0 < T <= 2*10^5、M = Π p_i^{e_i} < 10^9、Σ p_i^{e_i} <= 10^6、0 <= m <= n <= 10^18。
// 前計算は法だけを受け取ったあとの build() で行い、計測区間に入れる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  const int mod = fs.next_i32();
  vector<i64> ns(t), ms(t);
  for (int i = 0; i < t; ++i) ns[i] = fs.next_int(), ms[i] = fs.next_int();

  Solver sol(mod);
  vector<int> ans(t);

  auto t0 = chrono::steady_clock::now();
  sol.build();
  for (int i = 0; i < t; ++i) ans[i] = sol.query(ns[i], ms[i]);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
