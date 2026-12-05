#pragma once
#include "../common.hpp"
#include "neo/algo/optimize/matching/stable_matching.hpp"

// NeoLibrary の安定マッチングの部品で解く。提案する側の列をそのまま返す。
inline std::vector<int> run(int n, const std::vector<std::vector<int>>& pref_a,
                            const std::vector<std::vector<int>>& pref_b) {
    (void)n;
    return stable_matching(pref_a, pref_b).match_a;
}
