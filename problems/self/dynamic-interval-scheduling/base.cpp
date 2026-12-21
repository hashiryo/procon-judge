// 動的区間スケジューリング (自作、速さの測定用)。
//
// 提出は次を実装する。
//   std::vector<int> solve(int n, const std::vector<Op>& ops);
// ただし Op は
//   struct Op { int type, l, r; };
// で、type = 1 は半開区間 [l, r) の挿入、type = 2 は [l, r) の 1 つを削除する。
// 容量 n の集まりに操作を順に施し、各操作のあとの互いに重ならない区間の最大個数
// (終点と始点が等しい 2 つは重ならない) を並べて返す。
// 1 つの入力の形は
//   n q
//   (操作: 1 l r / 2 l r) x q 行
// で、0 <= n <= 10000、0 <= q <= 10000、0 <= l < r <= 10^9。
// 挿入のときは生きた区間の数が n 未満、削除のときは同じ区間 [l, r) が挿入されて残っている。
// ハーネスは計測区間の中で solve を 1 回呼び、返った答えの列を 1 行ずつ出す。
#include "pj.hpp"
#include <map>

struct Op {
  int type;
  int l;
  int r;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  if (!(0 <= n && n <= 10000 && 0 <= q && q <= 10000)) {
    fprintf(stderr, "input error: n = %d, q = %d\n", n, q);
    return 1;
  }
  vector<Op> ops(q);
  map<pair<int, int>, int> live;
  int live_count = 0;
  for (int k = 0; k < q; ++k) {
    int type, l, r;
    must_scan(scanf("%d %d %d", &type, &l, &r), 3);
    if (!(type == 1 || type == 2)) {
      fprintf(stderr, "input error: type = %d\n", type);
      return 1;
    }
    if (!(0 <= l && l < r && r <= 1000000000)) {
      fprintf(stderr, "input error: interval [%d, %d)\n", l, r);
      return 1;
    }
    const pair<int, int> key = {l, r};
    if (type == 1) {
      if (!(live_count < n)) {
        fprintf(stderr, "input error: insert [%d, %d) at capacity n = %d\n", l, r, n);
        return 1;
      }
      ++live[key], ++live_count;
    } else {
      auto it = live.find(key);
      if (it == live.end()) {
        fprintf(stderr, "input error: erase [%d, %d) not present\n", l, r);
        return 1;
      }
      --live_count;
      if (--it->second == 0) live.erase(it);
    }
    ops[k] = {type, l, r};
  }

  auto t0 = chrono::steady_clock::now();
  const vector<int> ans = solve(n, ops);
  auto t1 = chrono::steady_clock::now();

  if ((int)ans.size() != q) {
    fprintf(stderr, "output error: answer size %zu != q = %d\n", ans.size(), q);
    return 1;
  }
  string out;
  out.reserve((size_t)q * 7);
  for (int v : ans) {
    out += to_string(v);
    out += '\n';
  }
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
