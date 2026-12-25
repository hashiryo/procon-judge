// NeoLibrary の monge_shortest_paths (neo/algo/optimize/monge/monge_shortest_paths.hpp、sirkit の写し、O(n) の LARSCH) で、
// Alien DP の内側の最短路を解く。値は (距離, 辺の数) の組で、同じ距離なら辺の少ないほうを選ぶ。入出力は NeoLibrary の Scanner と
// Printer。中身は同じ問題の写し sirkit.cpp と同じ (lib-neo.cpp は O(M log M) の larsch_dp で、位置を P_y 個に展開する形)。
#include <compare>
#include <cstdint>
#include <numeric>
#include <vector>
#include "neo/algo/optimize/monge/monge_shortest_paths.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
struct State {
  std::int64_t value;
  int edges;
  State operator+(State o) const { return {value + o.value, edges + o.edges}; }
  auto operator<=>(const State &) const = default;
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
    const auto result = monge_shortest_paths(n + 1, [&](int from, int to) -> State {
      if (from == 0) return {penalty + to * sum[to - 1] - moment[to - 1], 1};
      const int mid = (from + to) / 2;
      const auto left = (moment[mid] - moment[from]) - from * (sum[mid] - sum[from]);
      const auto right = to * (sum[to - 1] - sum[mid]) - (moment[to - 1] - moment[mid]);
      return {penalty + left + right, 1};
    });
    // 番兵の終点へは、選んだ位置を 1 個以上通ってから着く。
    const auto suffix = [&](int from) -> State { return {penalty + moment[n] - moment[from] - from * (sum[n] - sum[from]), 1}; };
    State best = result.distances[1] + suffix(1);
    for (int from = 2; from <= n; ++from)
      if (const State v = result.distances[from] + suffix(from); v < best) best = v;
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
