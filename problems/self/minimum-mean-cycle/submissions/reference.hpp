#pragma once
// 参照実装 (提出でもある)。Karp の DP とは別の求め方で、平均の閾値を二分探索する。
// 平均 λ 未満の閉路があるかは、辺の重みを D * w - t (λ = t / D) に直したときの負閉路の有無で判定できる。
// 格子の幅を 1 / D、D = 2 N^2 にすると、答えの分母は N 以下なので、最後の幅 1 の格子区間に既約分数は 1 つだけ入る。
// 重みは整数で |w| <= 10^9、N <= 500 を前提にする (D * w や格子の番号が 64 bit に収まる)。
#include <array>
#include <climits>
#include <optional>
#include <utility>
#include <vector>

namespace mmc_reference_internal {
inline long long gcd_ll(long long a, long long b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b) {
    const long long t = a % b;
    a = b, b = t;
  }
  return a;
}

// 重み D * w - t の負閉路があるかを、すべて 0 から始める Bellman-Ford で見る。n 回目の緩和でも変われば負閉路。
// 負閉路があると距離はいくらでも下がるので、足し算があふれたら、その時点で負閉路があると分かる
// (閉路の無い歩行の重みの和は n * max|D * w - t| より下がらない)。
inline bool has_negative_cycle(int n, const std::vector<int> &us, const std::vector<int> &vs, const std::vector<long long> &ws, long long D, long long t) {
  const int m = (int)us.size();
  std::vector<long long> dist(n, 0), cost(m);
  for (int e = 0; e < m; ++e) cost[e] = D * ws[e] - t;
  for (int round = 0; round < n; ++round) {
    bool changed = false;
    for (int e = 0; e < m; ++e) {
      long long nd;
      if (__builtin_add_overflow(dist[us[e]], cost[e], &nd)) return true;
      if (nd < dist[vs[e]]) dist[vs[e]] = nd, changed = true;
    }
    if (!changed) return false;
  }
  return true;
}

// a / b の天井 (b > 0、a は負でもよい)。
inline long long ceil_div(long long a, long long b) {
  long long q = a / b;
  if (a % b != 0 && a > 0) ++q;
  return q;
}
}  // namespace mmc_reference_internal

// 平均が最小の閉路の平均を既約分数 (num / den、den > 0) で返す。閉路が無ければ nullopt。
inline std::optional<std::pair<long long, long long>> run(int n, const std::vector<std::array<long long, 3>> &es) {
  const int m = (int)es.size();
  if (n <= 0 || m == 0) return std::nullopt;
  std::vector<int> us(m), vs(m);
  std::vector<long long> ws(m);
  long long mn = LLONG_MAX, mx = LLONG_MIN;
  for (int e = 0; e < m; ++e) {
    us[e] = (int)es[e][0], vs[e] = (int)es[e][1], ws[e] = es[e][2];
    if (ws[e] < mn) mn = ws[e];
    if (ws[e] > mx) mx = ws[e];
  }
  const long long D = 2LL * n * n;
  auto test = [&](long long t) { return mmc_reference_internal::has_negative_cycle(n, us, vs, ws, D, t); };
  // 閉路の平均は mn 以上 mx 以下。mx + 1 / D より大きい格子で負閉路があれば閉路がある。
  const long long t_hi = mx * D + 1;
  if (!test(t_hi)) return std::nullopt;
  long long lo = mn * D, hi = t_hi;
  while (hi - lo > 1) {
    const long long mid = lo + (hi - lo) / 2;
    if (test(mid)) hi = mid;
    else lo = mid;
  }
  // 答えは [(hi - 1) / D, hi / D) にあり、分母 n 以下の分数はこの区間に 1 つだけ。
  for (long long d = 1; d <= n; ++d) {
    const long long k = mmc_reference_internal::ceil_div((hi - 1) * d, D);
    if ((__int128)k * D < (__int128)hi * d) {
      const long long g = mmc_reference_internal::gcd_ll(k, d);
      return std::pair<long long, long long>{k / g, d / g};
    }
  }
  return std::nullopt;  // 答えが必ず区間に入るので、ここには来ない
}
