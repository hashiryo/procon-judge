#pragma once
#include "common.hpp"

// 愚直解。Floyd-Warshall を i64 で回す O(n^3)。参照実装 (Dijkstra を n 回) とは別の考え方で、
// 小さい乱択 (gen.py の seed 1000 以上) の突き合わせに使う。
// 多重辺は最小の重みだけ残し、自己ループは対角の 0 に負けないので無視される。
inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    constexpr i64 INF = i64(4e18);
    vector<i64> d((size_t)n * n, INF);
    for (int v = 0; v < n; ++v) d[(size_t)v * n + v] = 0;
    for (auto &e : edges) {
        const size_t i = (size_t)e[0] * n + e[1];
        if (e[2] < d[i]) d[i] = e[2];
    }
    for (int k = 0; k < n; ++k) {
        const i64 *rowk = d.data() + (size_t)k * n;
        for (int i = 0; i < n; ++i) {
            i64 *row = d.data() + (size_t)i * n;
            const i64 dik = row[k];
            if (dik == INF) continue;
            for (int j = 0; j < n; ++j) {
                const i64 nd = dik + rowk[j];
                if (nd < row[j]) row[j] = nd;
            }
        }
    }
    for (auto &x : d)
        if (x == INF) x = APSP_UNREACHABLE;
    return d;
}
