// https://hydro.ac/p/spoj-PRIME1 (SPOJ PRIME1 "Prime Generator")
//
// 提出は次を実装する。
//   std::vector<std::vector<unsigned>> run(
//       const std::vector<std::array<unsigned, 2>>& qs);
//
// t 組 (1 <= t <= 10) の (m, n) を受け、各組について m <= p <= n の素数を昇順に返す。
// 1 <= m <= n <= 10^9、n - m <= 10^5。ハーネスは各組の素数を 1 行 1 個で書き、
// 組と組の間に空行を入れる。例は (1, 10)、(3, 5) で 2 3 5 7 と 3 5。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<unsigned, 2>> qs(t);
  for (auto &e : qs) e[0] = (unsigned)fs.next_int(), e[1] = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<vector<unsigned>> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  string out;
  char buf[16];
  for (size_t i = 0; i < r.size(); ++i) {
    if (i) out += '\n';
    for (unsigned p : r[i]) {
      char *e = put_u64(buf, p);
      *e++ = '\n';
      out.append(buf, e);
    }
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
