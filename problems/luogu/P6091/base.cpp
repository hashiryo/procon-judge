// https://hydro.ac/p/luogu-P6091 (「【模板】原根」、洛谷 P6091 の写し)
//
// 提出は次を実装する。
//   vector<vector<unsigned long long>> run(const vector<array<unsigned long long, 2>>& qs);
//
// T 件 (T <= 10) の (n, d) (2 <= n <= 10^6、1 <= d <= 200) を受け、各件について
// [c, g_d, g_{2d}, ..., g_{floor(c/d)*d}] を返す。c は n の原始根の個数で、g_1 < ... < g_c は
// 原始根を昇順に並べたもの。原始根が無ければ [0] を返す。ハーネスが c を 1 行、続きを
// 1 行 (空でも改行) で書く。1 から n - 1 で n と互いに素な数のうち、位数が φ(n) のものを
// 原始根とする。
// 例は (2,1)、(4,1)、(25,2)、(36,1)、(9,6)、(18,1) で、1/1、1/3、8/3 12 17 23、0/空、2/空、
// 2/5 11。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<u64, 2>> qs(t);
  for (auto &e : qs) e[0] = (u64)fs.next_int(), e[1] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<vector<u64>> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const auto &v : r) {
    char buf[24];
    char *p = put_u64(buf, v[0]);
    *p++ = '\n';
    out.append(buf, p);
    for (size_t j = 1; j < v.size(); ++j) {
      if (j > 1) out += ' ';
      p = put_u64(buf, v[j]);
      out.append(buf, p);
    }
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
