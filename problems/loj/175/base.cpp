// https://loj.ac/p/175 (「模立方根」)
//
// 提出は次を実装する。
//   vector<long long> run(const vector<array<unsigned long long, 2>>& qs);
//
// T 件 (T = 10^5) の (a, p) (p は 2^30 未満の奇素数、1 <= a < p) を受け、
// x^3 ≡ a (mod p) の解を 1 つ返す。解が無ければ -1 を返す。ハーネスが -1 を 0、
// それ以外をそのまま十進で書く。解は 1 つに決まらないので、チェッカが 3 乗と a の一致を
// 確かめる。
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
  const vector<i64> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(r.size() * 12);
  for (auto x : r) {
    char buf[24];
    char *p = put_u64(buf, x < 0 ? 0 : (u64)x);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
