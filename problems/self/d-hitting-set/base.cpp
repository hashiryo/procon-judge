// d-hitting set の FPT (自作、大きさ k 以下の hitting set、速さの測定用)。
//
// 提出は次を実装する。
//   std::optional<std::vector<int>> solve(int n, const std::vector<std::vector<int>> &sets, int k);
//
// n 頂点のハイパーグラフの辺の並び sets と k を受け、大きさが k 以下の hitting set の頂点の列を 1 つ返す
// (どの辺についても、その辺の頂点を少なくとも 1 つ含む頂点の集合)。そのような集合が無ければ std::nullopt。
// 頂点は 0 から n-1。辺の中の重複する頂点は 1 つとして扱う。返す列の順は問わない。
// ハーネスは計測区間のあとに返した列を確かめ (番号の範囲、重複が無いこと、大きさが k 以下、すべての辺を
// 当てること)、正しければ頂点の数を、std::nullopt なら -1 を、正しくなければ invalid を出力する。
// 1 つの入力の形は
//   n m k
//   s_0 v_{0,1} ... v_{0,s_0}
//   ...
// で、0 <= n <= 100000、0 <= m <= 200000、0 <= k <= 20、辺の大きさ s_i は 0 から 5、0 <= v < n。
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
  if (!(0 <= n && n <= 100000 && 0 <= m && m <= 200000 && 0 <= k && k <= 20)) {
    fprintf(stderr, "input error: n = %d, m = %d, k = %d\n", n, m, k);
    return 1;
  }
  vector<vector<int>> sets(m);
  for (int i = 0; i < m; ++i) {
    const int s = in.next_i32();
    if (!(0 <= s && s <= 5)) {
      fprintf(stderr, "input error: edge %d has size %d\n", i, s);
      return 1;
    }
    sets[i].resize(s);
    for (int j = 0; j < s; ++j) {
      const int v = in.next_i32();
      if (!(0 <= v && v < n)) {
        fprintf(stderr, "input error: edge %d has vertex %d out of range\n", i, v);
        return 1;
      }
      sets[i][j] = v;
    }
  }

  auto t0 = chrono::steady_clock::now();
  auto res = solve(n, sets, k);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  if (!res) {
    puts("-1");
  } else {
    bool ok = true;
    if ((int)res->size() > k) {
      ok = false;
      fprintf(stderr, "invalid: hitting set size %d exceeds k = %d\n", (int)res->size(), k);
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
      for (int i = 0; i < m; ++i) {
        if (sets[i].empty()) {
          ok = false;
          fprintf(stderr, "invalid: edge %d is empty\n", i);
          break;
        }
        bool hit = false;
        for (int v : sets[i])
          if (chosen[v]) {
            hit = true;
            break;
          }
        if (!hit) {
          ok = false;
          fprintf(stderr, "invalid: edge %d is not hit\n", i);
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
