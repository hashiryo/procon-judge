// https://hydro.ac/p/luogu-P4195 (洛谷 P4195 "【模板】扩展 BSGS / exBSGS")
//
// 提出は次を実装する。
//   vector<long long> run(const vector<array<unsigned long long, 3>>& qs);
//
// qs[i] = {a, p, b} で、a^x ≡ b (mod p) となる最小の非負の x を返す (無ければ -1)。
// p は合成数でもよい。1 <= a, p, b <= 10^9 で、問いの列は 0 0 0 の行で終わる
// (行そのものは入力にあり、問いには含めない)。Σ sqrt(p) <= 5*10^6。
// ハーネスが -1 を "No Solution" に直して書く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  vector<array<u64, 3>> qs;
  for (;;) {
    const u64 a = (u64)fs.next_int(), p = (u64)fs.next_int(), b = (u64)fs.next_int();
    if (a == 0 && p == 0 && b == 0) break;
    qs.push_back({a, p, b});
  }

  auto t0 = chrono::steady_clock::now();
  const vector<long long> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(r.size() * 12);
  for (auto x : r) {
    if (x < 0) out += "No Solution\n";
    else {
      out += to_string(x);
      out += '\n';
    }
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
