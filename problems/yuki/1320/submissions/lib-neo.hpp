#pragma once
#include "../common.hpp"
#include "neo/algo/compute/graph/minimum_cost_cycle.hpp"

// NeoLibrary の最小費用閉路の部品で解く。T で有向と無向を選ぶ。
inline long long run(int t, int n, const std::vector<std::array<int, 2>>& es, const std::vector<long long>& w) {
    if (t == 0) {
        const auto r = minimum_cost_cycle_undirected(n, es, w);
        return r ? (long long)r->weight : -1;
    }
    const auto r = minimum_cost_cycle_directed(n, es, w);
    return r ? (long long)r->weight : -1;
}
