#pragma once
#include "../common.hpp"
#include <cassert>

// 論文 (arXiv 2612.03886) 2 節の Report-and-Run を、擬似コードどおりに書いたもの。
// 優先度つき待ち行列を使わず、反復ごとに全 source が 1 頂点ずつ確定する。
//
// 鍵は (距離, ホップ数, 頂点番号) の辞書式。辺をたどる足し算は (重み, 1) を成分ごとに足す。
// ホップ数を持つので、重み 0 の辺をたどっても鍵が厳密に増え、Dijkstra と同じ
// 「確定した頂点の鍵はもう変わらない」が成り立つ。
//
// Report: 頂点 u に入る各辺 e = (s,u) について、u の確定済みの列 L[u] で s から未確定の
// 最初の頂点 (無ければ u のスタック H[u] の top) を、s の候補として H[s] に伝える。
// 候補が H[s] の top を下げたら、s を Q に積んで、s に入る辺へ伝播を続ける。
// Run: H[s] が空でない各 s について、H[s] の top の頂点を確定する。
namespace rr_basic_detail {

constexpr i64 INF_DIST = i64(4e18);

// (dist, hop, vertex) の辞書式。
[[gnu::always_inline]] inline bool key_less(i64 d1, int h1, int v1, i64 d2, int h2, int v2) {
    if (d1 != d2) return d1 < d2;
    if (h1 != h2) return h1 < h2;
    return v1 < v2;
}

struct Key {
    i64 d;
    int hop;
    int v;
};

}  // namespace rr_basic_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace rr_basic_detail;
    const int m = (int)edges.size();
    const size_t nn = (size_t)n * n;

    // 出る辺 (緩和に使う) と、入る辺 (Report に使う) の CSR。どちらも辺の番号を持つ。
    vector<int> ostart(n + 1, 0), istart(n + 1, 0);
    for (auto &e : edges) ++ostart[(int)e[0] + 1], ++istart[(int)e[1] + 1];
    for (int v = 0; v < n; ++v) ostart[v + 1] += ostart[v], istart[v + 1] += istart[v];
    vector<int> oto(m), oid(m), itail(m), iid(m);
    {
        vector<int> pos(ostart.begin(), ostart.end() - 1);
        for (int e = 0; e < m; ++e) {
            const int p = pos[edges[e][0]]++;
            oto[p] = (int)edges[e][1], oid[p] = e;
        }
    }
    {
        vector<int> pos(istart.begin(), istart.end() - 1);
        for (int e = 0; e < m; ++e) {
            const int p = pos[edges[e][1]]++;
            itail[p] = (int)edges[e][0], iid[p] = e;
        }
    }
    vector<i64> w(m);
    for (int e = 0; e < m; ++e) w[e] = edges[e][2];

    vector<i64> dist(nn, INF_DIST);
    vector<int> hop(nn, 0);
    const int wpr = (n + 63) / 64;
    vector<u64> settled((size_t)n * wpr, 0);
    vector<int> order(nn);  // L[s] は order[s*n + 0 .. Llen[s])
    vector<int> Llen(n, 0);
    vector<vector<Key>> H(n);
    vector<int> ptr(m, 0);

    auto is_settled = [&](int s, int v) {
        return (settled[(size_t)s * wpr + (v >> 6)] >> (v & 63)) & 1;
    };
    auto mark = [&](int s, int v) { settled[(size_t)s * wpr + (v >> 6)] |= u64(1) << (v & 63); };

    // D[s,v] が有限なら、鍵 (D[s,v], v) を H[s] に積む。top を下げたときだけ積み、Q に s を積む。
    auto offer = [&](int s, int v, vector<int> &Q) {
        const size_t i = (size_t)s * n + v;
        const i64 d = dist[i];
        if (d == INF_DIST) return;
        auto &st = H[s];
        if (!st.empty()) {
            const Key &tp = st.back();
            if (!key_less(d, hop[i], v, tp.d, tp.hop, tp.v)) return;
        }
        st.push_back({d, hop[i], v});
        Q.push_back(s);
    };

    auto settle = [&](int s, int v) {
        mark(s, v);
        const size_t base = (size_t)s * n;
        assert(Llen[s] < n);  // 同じ source で n 個を超えて確定することはない
        order[base + Llen[s]++] = v;
        const i64 d = dist[base + v];
        const int h = hop[base + v] + 1;
        for (int i = ostart[v]; i < ostart[v + 1]; ++i) {
            const size_t j = base + oto[i];
            const i64 cand = d + w[oid[i]];
            if (cand < dist[j] || (cand == dist[j] && h < hop[j])) dist[j] = cand, hop[j] = h;
        }
        auto &st = H[s];
        while (!st.empty() && is_settled(s, st.back().v)) st.pop_back();
    };

    for (int s = 0; s < n; ++s) dist[(size_t)s * n + s] = 0, settle(s, s);

    // 最初の反復では、まだ誰も Offer していないので H[s] は空。全 source を active に置き、
    // Report のあとで H が空になった source を落とす (補題 3 から、それは到達できる頂点を
    // すべて確定した source)。
    vector<int> active(n), next_active;
    for (int s = 0; s < n; ++s) active[s] = s;

    vector<int> Q;
    Q.reserve(4 * n + 16);
    for (int r = 1; r < n && !active.empty(); ++r) {
        Q.clear();
        for (int v = 0; v < n; ++v) Q.push_back(v);
        while (!Q.empty()) {
            const int u = Q.back();
            Q.pop_back();
            const int len = Llen[u];
            const int *row = order.data() + (size_t)u * n;
            for (int i = istart[u]; i < istart[u + 1]; ++i) {
                const int e = iid[i];
                const int s = itail[i];
                int &p = ptr[e];
                while (p < len && is_settled(s, row[p])) ++p;
                if (p < len) {
                    offer(s, row[p], Q);
                } else if (!H[u].empty()) {
                    offer(s, H[u].back().v, Q);
                }
            }
        }
        next_active.clear();
        for (int s : active) {
            if (H[s].empty()) continue;
            settle(s, H[s].back().v);
            next_active.push_back(s);
        }
        active.swap(next_active);
    }

    for (size_t i = 0; i < nn; ++i)
        if (dist[i] == INF_DIST) dist[i] = APSP_UNREACHABLE;
    return dist;
}
