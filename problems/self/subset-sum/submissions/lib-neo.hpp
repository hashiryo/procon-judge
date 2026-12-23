#pragma once
// NeoLibrary の ReachableSums。記事の方法と、bit の列をずらす方法のうち、1 つ足すたびに安いほうを使う。
#include <numeric>
#include <vector>
#include "neo/algo/optimize/knapsack/ReachableSums.hpp"
inline std::vector<std::vector<int>> solve(const std::vector<int>& a, const std::vector<int>& xs) {
 ReachableSums s(std::accumulate(a.begin(), a.end(), 0));
 for (int x : a) s.add(x);
 std::vector<std::vector<int>> r;
 for (int x : xs) r.push_back(s.contains(x) ? s.pick(x) : std::vector<int>{-1});
 return r;
}
