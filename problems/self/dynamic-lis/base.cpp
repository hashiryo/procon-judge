// 動的最長増加部分列 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   std::vector<int> solve(int n, const std::vector<Op>& ops);
// ただし Op は
//   struct Op { int type, pos, x; };
// で、type = 1 は rank pos に x を挿入、type = 2 は rank pos の要素を消す (x は 0)、
// type = 3 は rank pos の要素を x に置き換える。
// 容量 n の列に操作を順に施し、各操作のあとの列の厳密増加の最長部分列 (LIS) の長さを並べて返す。
// 1 つの入力の形は
//   n q
//   (操作: 1 i x / 2 i / 3 i x のどれか)
//   ...
// で、0 <= n <= 10000、0 <= q <= 10000、値は -10^9 以上 10^9 以下。
// ハーネスは計測区間の中で solve を 1 回呼び、返った答えの列を 1 行ずつ出す。
#include "pj.hpp"

struct Op {
  int type;
  int pos;
  int x;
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
  int len = 0;
  for (int k = 0; k < q; ++k) {
    int type, pos, x = 0;
    must_scan(scanf("%d %d", &type, &pos), 2);
    if (type == 1) {
      must_scan(scanf("%d", &x), 1);
      if (!(0 <= pos && pos <= len && len < n)) {
        fprintf(stderr, "input error: insert (%d, %d) at len = %d, n = %d\n", pos, x, len, n);
        return 1;
      }
      ++len;
    } else if (type == 2) {
      if (!(0 <= pos && pos < len)) {
        fprintf(stderr, "input error: erase (%d) at len = %d\n", pos, len);
        return 1;
      }
      --len;
    } else if (type == 3) {
      must_scan(scanf("%d", &x), 1);
      if (!(0 <= pos && pos < len)) {
        fprintf(stderr, "input error: replace (%d, %d) at len = %d\n", pos, x, len);
        return 1;
      }
    } else {
      fprintf(stderr, "input error: type = %d\n", type);
      return 1;
    }
    if (type != 2 && !(-1000000000 <= x && x <= 1000000000)) {
      fprintf(stderr, "input error: value = %d\n", x);
      return 1;
    }
    ops[k] = {type, pos, x};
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
