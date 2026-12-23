// https://judge.yosupo.jp/problem/pow_of_formal_power_series_sparse
//
// 提出は次を実装する。
//   vector<u32> run(int n, u64 m, const vector<pair<int, u32>> &f);
// 返す列の要素は、u32 のほかに、val() で値を返す型 (法を持つ整数) でもよい。u32 への写しは、計測の外でする。
// f は (次数, 係数) の組を次数の昇順に並べた疎な冪級数 (K ≤ 10 項、係数は 0 でない、次数 < n ≤ 10^6、mod 998244353)。
// f^m (0 ≤ m ≤ 10^18) の先頭 n 項を返す。K = 0 (f = 0) もあり、0^0 = 1 とする。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib.hpp"
#endif
#include SUBMISSION_HPP
template <class T> vector<u32> plain(const vector<T> &g) {
  vector<u32> r(g.size());
  for (size_t i = 0; i < g.size(); ++i) {
    if constexpr (is_same_v<T, u32>) r[i] = g[i];
    else r[i] = g[i].val();
  }
  return r;
}
signed main() {
  int n, k;
  u64 m;
  must_scan(scanf("%d %d %llu", &n, &k, &m), 3);
  vector<pair<int, u32>> f(k);
  for (auto &[i, a] : f) must_scan(scanf("%d %u", &i, &a), 2);
  auto t0 = chrono::steady_clock::now();
  const auto g = run(n, m, f);
  auto t1 = chrono::steady_clock::now();
  print_all(plain(g), ' ');
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
