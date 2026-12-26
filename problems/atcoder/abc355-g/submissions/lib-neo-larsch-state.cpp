// lib-neo-monge.cpp と同じ解き方 (値は (距離, 辺の数) の組、頂点は位置ごとに 1 つ) の内側の最短路を、NeoLibrary の larsch_dp
// (neo/algo/optimize/monge/larsch_dp.hpp、w の評価は O(n log n) 回) で解く。monge_shortest_paths (評価は O(n) 回) との差だけを
// 見るための提出で、費用の式と入出力は lib-neo-monge.cpp と同じ。larsch_dp は値の型の numeric_limits を使うので、組にも定義する。
#include <compare>
#include <cstdint>
#include <limits>
#include <numeric>
#include <vector>
#include "neo/algo/optimize/monge/larsch_dp.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
struct State {
  std::int64_t value = 0;
  int edges = 0;
  State() = default;
  State(std::int64_t v, int e = 0) : value(v), edges(e) {}
  State operator+(State o) const { return {value + o.value, edges + o.edges}; }
  auto operator<=>(const State &) const = default;
};
template <> struct std::numeric_limits<State> {
  static State max() { return {std::numeric_limits<std::int64_t>::max(), 0}; }
};
int main() {
  Scanner in;
  Printer out;
  int n, k;
  in >> n >> k;
  std::vector<std::int64_t> sum(n + 1), moment(n + 1);
  for (int i = 1; i <= n; ++i) {
    std::int64_t p;
    in >> p;
    sum[i] = sum[i - 1] + p, moment[i] = moment[i - 1] + p * i;
  }
  const auto evaluate = [&](std::int64_t penalty) {
    const auto dist = larsch_dp<State>(n, [&](int to, int from) -> State {
      if (from == 0) return {penalty + to * sum[to - 1] - moment[to - 1], 1};
      const int mid = (from + to) / 2;
      const auto left = (moment[mid] - moment[from]) - from * (sum[mid] - sum[from]);
      const auto right = to * (sum[to - 1] - sum[mid]) - (moment[to - 1] - moment[mid]);
      return {penalty + left + right, 1};
    });
    // 番兵の終点へは、選んだ位置を 1 個以上通ってから着く。
    const auto suffix = [&](int from) -> State { return {penalty + moment[n] - moment[from] - from * (sum[n] - sum[from]), 1}; };
    State best = dist[1] + suffix(1);
    for (int from = 2; from <= n; ++from)
      if (const State v = dist[from] + suffix(from); v < best) best = v;
    return best;
  };
  std::int64_t low = -1, high = sum[n] * n + 1;
  while (high - low > 1) {
    const auto mid = std::midpoint(low, high);
    if (evaluate(mid).edges <= k + 1) high = mid;
    else low = mid;
  }
  out << evaluate(high).value - (k + 1) * high << '\n';
}
