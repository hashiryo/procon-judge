// 【模板】线段树 3（区间最值操作、区间历史最值）(洛谷 P6242)
//
// 長さ n の列 A と、A と同じ値から始まる履歴 B がある。m 回の操作のたびに B を B = max(B, A) にする。
//   1 l r k: A の [l, r] に k を足す (k は負もある)
//   2 l r v: A の [l, r] を min(A_i, v) にする
//   3 l r  : [l, r] の和
//   4 l r  : [l, r] の最大
//   5 l r  : [l, r] の B の最大
// 1 <= n, m <= 5 * 10^5、|A_i| <= 5 * 10^8、|k| <= 2000、|v| <= 5 * 10^8。問題文は Hydro の写しで読んだ。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &a);                      // 初期の列。構築はしない。
//     vector<long long> run(const vector<array<long long, 4>> &ops);  // ここだけ測る。
//   };
//   ops は (種類, l, r, x) で、l と r は 0 始まりで r を含まない。
//     1 l r k: 区間加算、2 l r v: 区間 chmin、3 l r: 和、4 l r: 最大、5 l r: 歴史最大。
//   run は 3、4、5 の答えを操作の順に返す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32(), m = in.next_i32();
  vector<long long> a(n);
  for (auto &x : a) x = in.next_int();
  vector<array<long long, 4>> ops(m);
  for (auto &e : ops) {
    e[0] = in.next_int(), e[1] = in.next_int() - 1, e[2] = in.next_int(), e[3] = 0;
    if (e[0] <= 2) e[3] = in.next_int();
  }

  Solver sol(n, a);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
