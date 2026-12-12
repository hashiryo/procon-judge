// https://hydro.ac/p/luogu-P5491 (「【模板】二次剩余」、洛谷 P5491 の写し)
//
// 提出は次を実装する。
//   vector<long long> run(const vector<array<unsigned long long, 2>>& qs);
//
// T 件 (T <= 10^4) の (N, p) (0 <= N, p <= 10^9 + 9、p は奇素数) を受け、x^2 ≡ N (mod p)
// の解のうち小さい方を返す。解が無ければ -1 を返す。ハーネスが -1 を Hola!、それ以外を
// 小さい方の解と p からの差の 1 個か 2 個の十進で書く (解が 0 のときは 0 だけ)。
// 例は (5, 1000000009)、(4, 1000000009)、(0, 19260817) で、
// 383008016 616991993、2 1000000007、0。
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
  out.reserve(r.size() * 16);
  for (size_t i = 0; i < r.size(); ++i) {
    if (r[i] < 0) {
      out += "Hola!\n";
      continue;
    }
    char buf[32];
    char *p = put_u64(buf, (u64)r[i]);
    if (r[i] != 0) {
      *p++ = ' ';
      p = put_u64(p, qs[i][1] - (u64)r[i]);
    }
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
