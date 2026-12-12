// CPU 监控 (洛谷 P4314)
//
// 長さ n の列 (CPU 使用率) と、同じ値から始まる履歴 B がある。操作のたびに B を B = max(B, A) にする。
//   Q l r  : [l, r] の今の最大
//   A l r  : [l, r] のこれまでの最大 (B の最大)
//   P l r z: [l, r] に z を足す
//   C l r z: [l, r] を z にする
// n, m <= 10^5、値は 32 bit の符号つき整数に収まる。問題文は Hydro の写しで読んだ。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &a);                      // 初期の列。構築はしない。
//     vector<long long> run(const vector<array<long long, 4>> &ops);  // ここだけ測る。
//   };
//   ops は (種類, l, r, x) で、l と r は 0 始まりで r を含まない。種類は 0 = Q、1 = A、2 = P、3 = C。
//   run は Q と A の答えを、操作の順に返す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<long long> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);
  int m;
  must_scan(scanf("%d", &m), 1);
  vector<array<long long, 4>> ops(m);
  for (auto &e : ops) {
    const string t = read_token();
    e[0] = t == "Q" ? 0 : t == "A" ? 1 : t == "P" ? 2 : 3;
    long long l, r;
    must_scan(scanf("%lld %lld", &l, &r), 2);
    e[1] = l - 1, e[2] = r, e[3] = 0;
    if (e[0] >= 2) must_scan(scanf("%lld", &e[3]), 1);
  }

  Solver sol(n, a);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
