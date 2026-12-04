// https://judge.yosupo.jp/problem/static_range_mode_query
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<int> &a);      // 列から作る。計測区間の中。
//     array<int, 2> query(int l, int r);          // {a[l, r) の最頻値, その出現回数}。0 <= l < r <= N
//   };
//
// 構築とクエリの両方を計測区間に入れる。クエリは 1 つずつ渡し、その場で答えさせる。先のクエリを読んで
// まとめて解く実装 (Mo など) はここでは比べない。最頻値が複数あるときはどれを出してもよい。a_i は
// 0 以上 10^9 以下で int に収まる。出力は 1 クエリ 1 行で "x freq"。Q = 0 なら何も書かない。
// 設計は algo-notes の notes/neo-library-algebra.md の末尾と、区間最頻値の記録。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> a(n);
  for (auto &x : a) must_scan(scanf("%d", &x), 1);
  vector<array<int, 2>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  vector<array<int, 2>> ans(q);

  auto t0 = chrono::steady_clock::now();
  Solver s(a);
  for (int i = 0; i < q; ++i) ans[i] = s.query(qs[i][0], qs[i][1]);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(ans.size() * 24);
  for (const auto &p : ans) {
    out += to_string(p[0]);
    out += ' ';
    out += to_string(p[1]);
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
