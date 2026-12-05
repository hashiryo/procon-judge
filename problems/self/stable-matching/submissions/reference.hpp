#pragma once
#include "../common.hpp"
#include <vector>

// 参照実装。Gale–Shapley を、受ける側の順位の表を作ってから、提案する側を 1 人ずつ列の先頭から出して書く。
inline std::vector<int> run(int n, const std::vector<std::vector<int>>& pref_a,
                            const std::vector<std::vector<int>>& pref_b) {
    std::vector<std::vector<int>> rank(n, std::vector<int>(n));
    for (int j = 0; j < n; ++j)
        for (int k = 0; k < n; ++k) rank[j][pref_b[j][k]] = k;
    std::vector<int> match_a(n, -1), match_b(n, -1), next(n, 0), free_a;
    free_a.reserve(n);
    for (int i = 0; i < n; ++i) free_a.push_back(i);
    while (!free_a.empty()) {
        const int i = free_a.back();
        free_a.pop_back();
        while (next[i] < n) {
            const int j = pref_a[i][next[i]++];
            const int cur = match_b[j];
            if (cur < 0) {
                match_a[i] = j, match_b[j] = i;
                break;
            }
            if (rank[j][i] < rank[j][cur]) {
                match_a[cur] = -1, free_a.push_back(cur);
                match_a[i] = j, match_b[j] = i;
                break;
            }
        }
    }
    return match_a;
}
