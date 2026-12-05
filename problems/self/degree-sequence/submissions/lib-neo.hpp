#pragma once
#include "../common.hpp"
#include "neo/algo/decide/graph/degree_sequence.hpp"

// NeoLibrary の次数列の部品で解く。Erdős–Gallai で判定してから、Havel–Hakimi で辺を構成する。
inline std::optional<std::vector<std::array<int, 2>>> build(int n, const std::vector<int>& deg) {
    if (!is_graphical(deg)) return std::nullopt;
    return havel_hakimi(deg);
}
