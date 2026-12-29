// https://atcoder.jp/contests/abc333/tasks/abc333_g (ABC 333 G「Nearest Fraction」)
//
// 1 未満の正実数 r (小数以下 18 桁まで) と正整数 N が与えられる。
// 0 <= p <= q <= N、gcd(p, q) = 1 の組のうち |r - p/q| を最小にするものを求め、
// 複数あるときは p/q が最小のものの p と q を答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const std::string &r, unsigned long long n);  // 計測区間の外。
//     void run();                                          // ここだけ測る。
//     std::pair<unsigned long long, unsigned long long> answer() const;  // (p, q)
//   };
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-search.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  const string r = read_token();
  long long n;
  must_scan(scanf("%lld", &n), 1);

  Solver sol(r, (unsigned long long)n);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const auto [p, q] = sol.answer();
  printf("%llu %llu\n", p, q);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
