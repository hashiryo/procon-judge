// https://hydro.ac/p/luogu-P4777 (洛谷 P4777「【模板】扩展中国剩余定理（EXCRT）」)
//
// 提出は次を実装する。
//   std::optional<unsigned long long> run(const std::vector<unsigned long long>& a,
//                                         const std::vector<unsigned long long>& b);
//
// n (1 <= n <= 10^5) 本の合同式 x ≡ b[i] (mod a[i]) を読み、最小の非負解を返す。
// 1 <= a[i] <= 10^12、0 <= b[i] <= 10^12 で、すべての法の最小公倍数は 10^18 以下、
// 解は必ずある。b[i] は法より大きくてよい (法で割った余りで読む)。
// 解が無いときは std::nullopt を返し、ハーネスが -1 と書く。本番のケースには無いが、
// 突き合わせ用の小さい種には入れてある。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<u64> a(n), b(n);
  for (int i = 0; i < n; ++i) a[i] = (u64)fs.next_int(), b[i] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto ans = run(a, b);
  auto t1 = chrono::steady_clock::now();

  if (ans) printf("%llu\n", *ans);
  else fputs("-1\n", stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
