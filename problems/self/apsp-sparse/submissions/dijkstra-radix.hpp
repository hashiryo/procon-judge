#pragma once
#include "../common.hpp"
#include "neo/base/ds/set/RadixHeap.hpp"

// dijkstra-pq と同じ Dijkstra を、NeoLibrary の RadixHeap で回す。鍵は u64 の距離、値は頂点。
// RadixHeap は「押す鍵が前に取り出した鍵以上」を前提にするので、source ごとに作り直す
// (前の source の最後の鍵より小さい 0 を押すことになるため)。押し直しの古い項目は、
// 取り出した鍵を今の距離と比べて読み飛ばす。
inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    const int m = (int)edges.size();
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
    for (int s = 0; s < n; ++s) {
        fill(dist.begin(), dist.end(), -1);
        RadixHeap<u64, int> heap;
        dist[s] = 0;
        heap.push(0, s);
        while (!heap.empty()) {
            const auto [key, v] = heap.pop();
            if ((i64)key != dist[v]) continue;
            const i64 d = (i64)key;
            for (int i = start[v]; i < start[v + 1]; ++i) {
                const int x = to[i];
                const i64 nd = d + edges[id[i]][2];
                if (dist[x] < 0 || nd < dist[x]) {
                    dist[x] = nd;
                    heap.push((u64)nd, x);
                }
            }
        }
        i64 *row = result.data() + (size_t)s * n;
        for (int v = 0; v < n; ++v) row[v] = dist[v];
    }
    return result;
}
