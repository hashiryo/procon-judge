// 頂点被覆の FPT (自作、大きさ k 以下の被覆、速さの測定用)。
//
// 提出は次を実装する。
//   std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k);
//
// n 頂点の無向グラフの辺の並び es と k を受け、大きさが k 以下の頂点被覆の頂点の列を 1 つ返す
// (辺のどちらかの端を少なくとも 1 つ含む頂点の集合)。そのような被覆が無ければ std::nullopt。頂点は
// 0 から n-1。自己ループは無視し、多重辺は 1 本として扱う。返す列の順は問わない。
// ハーネスは計測区間のあとに返した列を確かめ (番号の範囲、重複が無いこと、大きさが k 以下、すべての辺を
// 覆うこと)、正しければ頂点の数を、std::nullopt なら -1 を、正しくなければ invalid を出力する。
// 1 つの入力の形は
//   n m k
//   u_0 v_0
//   ...
// で、0 <= n <= 100000、0 <= m <= 200000、0 <= k <= 20、0 <= u_i, v_i < n。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  const int k = in.next_i32();
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) es[i] = {in.next_i32(), in.next_i32()};
  if (!(0 <= n && n <= 100000 && 0 <= m && m <= 200000 && 0 <= k && k <= 20)) {
    fprintf(stderr, "input error: n = %d, m = %d, k = %d\n", n, m, k);
    return 1;
  }
  for (const auto &e : es) {
    if (!(0 <= e[0] && e[0] < n && 0 <= e[1] && e[1] < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", e[0], e[1]);
      return 1;
    }
  }

  auto t0 = chrono::steady_clock::now();
  auto res = solve(n, es, k);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  if (!res) {
    puts("-1");
  } else {
    bool ok = true;
    if ((int)res->size() > k) {
      ok = false;
      fprintf(stderr, "invalid: cover size %d exceeds k = %d\n", (int)res->size(), k);
    }
    vector<char> chosen(n, 0);
    if (ok)
      for (int v : *res) {
        if (v < 0 || v >= n || chosen[v]) {
          ok = false;
          fprintf(stderr, "invalid: vertex %d is out of range or duplicated\n", v);
          break;
        }
        chosen[v] = 1;
      }
    if (ok)
      for (const auto &e : es) {
        if (e[0] == e[1]) continue;
        if (!chosen[e[0]] && !chosen[e[1]]) {
          ok = false;
          fprintf(stderr, "invalid: edge (%d, %d) is not covered\n", e[0], e[1]);
          break;
        }
      }
    if (ok)
      printf("%d\n", (int)res->size());
    else
      puts("invalid");
  }
  report_metrics(ns);
  return 0;
}
