// https://hydro.ac/p/spoj-GCD2 (SPOJ GCD2)
//
// 提出は次を実装する。
//   std::vector<std::string> run(const std::vector<unsigned long long>& as,
//                                const std::vector<std::string>& bs);
//
// 行数 t と、t 行の (A, B) を読み、gcd(A, B) を十進の文字列で返す。
// 0 <= A <= 40000、A <= B < 10^250。B は 250 桁までなので文字列で受け渡す。
// A = 0 のときは gcd(0, B) = B で、答えが B 自身 (250 桁) になることに注意する。
// 例は (2, 6) と (10, 11) で (2, 1)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<u64> as(t);
  vector<string> bs(t);
  for (int i = 0; i < t; ++i) {
    unsigned long long a;
    must_scan(scanf("%llu", &a), 1);
    as[i] = a;
    bs[i] = read_token();
  }

  auto t0 = chrono::steady_clock::now();
  const auto r = run(as, bs);
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const auto &s : r) {
    out += s;
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
