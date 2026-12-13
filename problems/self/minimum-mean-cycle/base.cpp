// 最小平均閉路 (自作)。有向の重みつきグラフを受け、閉路の平均重み (辺の重みの和 / 辺の数) の最小を返す。
// 自己ループと平行な辺も閉路とみなす。
//
// 提出は次を実装する。
//   std::optional<std::pair<long long, long long>> run(int n, const vector<array<long long, 3>> &es);
//   es[e] = {u, v, w} は u から v へ向かう重み w の辺。答えは平均 num / den を既約分数 (first = num、
//   second = den > 0) で返す。閉路が無ければ nullopt。
//
// 比べるのは Karp の O(VE) の DP (NeoLibrary の minimum_mean_cycle) と、平均を二分探索して負閉路を
// 判定する参照実装。
//
// seed ごとの中身 (gen.py と同じ)。
//   0: 見本。N = 4、2 つの閉路がある (答え 3)
//   1: 閉路が無い (DAG。負の重みの辺を含む。答え none)
//   2: 自己ループ。負の自己ループが答え (-3)
//   3: 多重辺。同じ 2 頂点の間に重みの違う辺を重ねる (答え 0)
//   4: 負の重み。負の閉路が 1 つだけある (答え -1/3)
//   5: 全部同じ重み (答え 3)
//   6: 1 つの閉路だけ。ほかの辺は閉路へ入る木 (答え 7/4)
//   7: 強連結でない。2 つの閉路のうち平均の小さいほうが答え (答え 4/3)
//   8: 制約いっぱいのランダム (N = 500、M = 10^4、重みは -10^9 以上 10^9 以下)
//   9: 遅くなりやすい形。分母 500 の閉路と、正の重みの辺 9500 本 (答え 1/500)
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<long long, 3>> es(m);
  for (auto &e : es) must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);

  auto t0 = chrono::steady_clock::now();
  const auto res = run(n, es);
  auto t1 = chrono::steady_clock::now();

  if (res) printf("%lld %lld\n", res->first, res->second);
  else printf("none\n");

  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
