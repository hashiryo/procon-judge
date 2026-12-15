#pragma once
// NeoLibrary の topological_sort (neo/algo/decide/graph/topological_sort.hpp)。Kahn の方法。
#include <utility>
#include <vector>

#include "neo/algo/decide/graph/topological_sort.hpp"

inline std::vector<int> run(int n, const std::vector<std::pair<int, int>> &edges) {
  auto r = topological_sort(n, edges);
  return r ? *r : std::vector<int>();
}
