// https://hydro.ac/p/luogu-P4718 (「【模板】Pollard-Rho」、洛谷 P4718 の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// T 件 (T <= 350) の n (2 <= n <= 10^18) を受け、n が素数なら 0、そうでなければ最大の
// 素因数を順に返す。ハーネスが 0 を Prime、それ以外を十進で書く。
// 例は (2, 13, 134, 8897, 1234567654321, 10^12) で
// (Prime, Prime, 67, 41, 4649, 5)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ns(t);
  for (auto &x : ns) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(ns);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(r.size() * 8);
  for (auto x : r) {
    if (x == 0) {
      out += "Prime\n";
    } else {
      char buf[24];
      char *p = put_u64(buf, x);
      *p++ = '\n';
      out.append(buf, p);
    }
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
