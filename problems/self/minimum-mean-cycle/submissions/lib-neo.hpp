#pragma once
// NeoLibrary の minimum_mean_cycle (neo/algo/compute/graph/minimum_mean_cycle.hpp)。Karp の O(VE) の DP。
#include <array>
#include <optional>
#include <utility>
#include <vector>

#include "neo/algo/compute/graph/minimum_mean_cycle.hpp"

inline std::optional<std::pair<long long, long long>> run(int n, const std::vector<std::array<long long, 3>> &es) {
  std::vector<std::array<int, 2>> ee(es.size());
  std::vector<long long> w(es.size());
  for (size_t i = 0; i < es.size(); ++i) {
    ee[i] = {(int)es[i][0], (int)es[i][1]};
    w[i] = es[i][2];
  }
  const auto r = minimum_mean_cycle(n, ee, w);
  if (!r) return std::nullopt;
  return std::pair<long long, long long>{r->num, r->den};
}
