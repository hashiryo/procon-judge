#pragma once
#include "../common.hpp"
#include <queue>
#include <vector>

// 手書きの実装。閉路のいちばん小さい頂点を決めず、全頂点から Dijkstra を回して、閉じる辺を足す。
//   有向: s から Dijkstra して、s へ入る辺 (u -> s) ごとに dist[u] + w を候補にする。
//   無向: s から Dijkstra して、最短路の木の辺でない辺 (a, b) ごとに dist[a] + dist[b] + w を候補にする。
// 木の辺をそのまま使うと往復になるので、その辺だけを除く (平行な辺は別の辺なので使える)。
// O(n * m log n)。
inline long long run(int t, int n, const std::vector<std::array<int, 2>>& es, const std::vector<long long>& w) {
    const int m = (int)es.size();
    const long long INF = (long long)4e18;
    struct Arc {
        int to, e;
        long long w;
    };
    std::vector<std::vector<Arc>> adj(n);
    for (int e = 0; e < m; ++e) {
        const int a = es[e][0], b = es[e][1];
        adj[a].push_back({b, e, w[e]});
        if (t == 0) adj[b].push_back({a, e, w[e]});
    }
    long long best = INF;
    std::vector<long long> dist(n);
    std::vector<int> par_e(n);
    std::priority_queue<std::pair<long long, int>, std::vector<std::pair<long long, int>>, std::greater<>> pq;
    for (int s = 0; s < n; ++s) {
        std::fill(dist.begin(), dist.end(), INF), std::fill(par_e.begin(), par_e.end(), -1);
        dist[s] = 0, pq.push({0, s});
        while (!pq.empty()) {
            const auto [d, v] = pq.top();
            pq.pop();
            if (d != dist[v]) continue;
            for (const Arc& a : adj[v])
                if (d + a.w < dist[a.to]) dist[a.to] = d + a.w, par_e[a.to] = a.e, pq.push({dist[a.to], a.to});
        }
        if (t == 1) {
            for (int e = 0; e < m; ++e)
                if (es[e][1] == s && dist[es[e][0]] < INF) best = std::min(best, dist[es[e][0]] + w[e]);
        } else {
            for (int e = 0; e < m; ++e) {
                const int a = es[e][0], b = es[e][1];
                if (par_e[a] == e || par_e[b] == e) continue;  // 最短路の木の同じ辺を往復しない
                if (dist[a] == INF || dist[b] == INF) continue;
                best = std::min(best, dist[a] + dist[b] + w[e]);
            }
        }
    }
    return best == INF ? -1 : best;
}
