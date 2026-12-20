// 最短共通超系列 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   int solve(const std::vector<std::string> &ss);
//
// 文字列の列 ss を受け、ss のすべての文字列を部分列として含む最短の文字列 (最短共通超系列) の
// 長さを返す。
// 1 つの入力の形は
//   k
//   s_0
//   ...
//   s_{k-1}
// で、1 <= k <= 5、1 <= |s_i| <= 30、文字は英小文字 a-z、∏(|s_i| + 1) <= 10^6。
// ハーネスは計測区間の中で solve を 1 回呼び、返った数を 1 行に出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int k;
  must_scan(scanf("%d", &k), 1);
  if (!(1 <= k && k <= 5)) {
    fprintf(stderr, "input error: k = %d\n", k);
    return 1;
  }
  vector<string> ss(k);
  long long prod = 1;
  for (int i = 0; i < k; ++i) {
    ss[i] = read_token();
    if (ss[i].empty() || ss[i].size() > 30) {
      fprintf(stderr, "input error: length of s_%d = %zu\n", i, ss[i].size());
      return 1;
    }
    for (char c : ss[i]) {
      if (c < 'a' || c > 'z') {
        fprintf(stderr, "input error: s_%d has a non-lowercase character\n", i);
        return 1;
      }
    }
    prod *= (long long)ss[i].size() + 1;
  }
  if (prod > 1000000) {
    fprintf(stderr, "input error: product = %lld\n", prod);
    return 1;
  }

  auto t0 = chrono::steady_clock::now();
  const int ans = solve(ss);
  auto t1 = chrono::steady_clock::now();

  printf("%d\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
