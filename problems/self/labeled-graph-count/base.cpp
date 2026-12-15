// 連結なラベル付きグラフの数え上げ (自作)。N を受け、n = 1, ..., N の連結なグラフの数を
// mod 998244353 で返す。頂点は 1..n の番号で区別し、辺は 2 頂点の組で、自己ループと多重辺は無い。
//
// 提出は次を実装する。
//   std::vector<unsigned> run(int n);
//
// 1 行目に N (1 <= N <= 10^6)。返す列は n の順で、ハーネスが 1 行 1 個で書く。
//
// seed ごとの中身 (gen.py と同じ)。
//   0: 見本。N = 4 (1、1、4、38)
//   1: N = 1
//   2: N = 2
//   3: N = 3
//   4: N = 10
//   5: N = 1000
//   6: N = 100000
//   7: N = 1000000 (制約いっぱい)
//   8: N = 999983 (NTT の長さが 2 の冪から最も遠い、制約いっぱいの近く)
//   9: N = 524288 (2 の冪)
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);

  auto t0 = chrono::steady_clock::now();
  const vector<unsigned> r = run(n);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
