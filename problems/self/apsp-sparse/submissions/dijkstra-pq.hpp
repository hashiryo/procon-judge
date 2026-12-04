#pragma once
#include "../common.hpp"
#include <queue>

// 競プロで普通に書く Dijkstra を n 回。待ち行列は std::priority_queue で、
// 距離が改善するたびに積み、取り出すときに今の距離と比べて古い項目を読み飛ばす。
// 距離の表は行 (source) ごとに 1 本の配列にし、最後にまとめて返す。
inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    const int m = (int)edges.size();
    // 出る辺の CSR。行き先と辺の番号を並べ、重みは辺の番号で引く。
    vector<int> start(n + 1, 0);
    for (auto &e : edges) ++start[(int)e[0] + 1];
    for (int v = 0; v < n; ++v) start[v + 1] += start[v];
    vector<int> to(m), id(m);
    {
        vector<int> pos(start.begin(), start.end() - 1);
        for (int e = 0; e < m; ++e) {
            const int p = pos[edges[e][0]]++;
            to[p] = (int)edges[e][1];
            id[p] = e;
        }
    }

    vector<i64> result((size_t)n * n, APSP_UNREACHABLE);
    vector<i64> dist(n);
    using Item = pair<i64, int>;
    for (int s = 0; s < n; ++s) {
        fill(dist.begin(), dist.end(), -1);
        priority_queue<Item, vector<Item>, greater<Item>> heap;
        dist[s] = 0;
        heap.push({0, s});
        while (!heap.empty()) {
            const auto [d, v] = heap.top();
            heap.pop();
            if (d != dist[v]) continue;
            for (int i = start[v]; i < start[v + 1]; ++i) {
                const int x = to[i];
                const i64 nd = d + edges[id[i]][2];
                if (dist[x] < 0 || nd < dist[x]) {
                    dist[x] = nd;
                    heap.push({nd, x});
                }
            }
        }
        i64 *row = result.data() + (size_t)s * n;
        for (int v = 0; v < n; ++v) row[v] = dist[v];
    }
    return result;
}
