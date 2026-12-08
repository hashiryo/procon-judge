#pragma once
#include "../common.hpp"
#include <cassert>
#include <cstdint>

// 論文: "Pruned Report-and-Run: An Optimal APSP Algorithm under the Path-Comparison Model"
// (Kawarabayashi、Kohara、Masuda、arXiv 2612.10885)。6.3 節の Double-Pruned 変種を、非負の
// 整数の重み向けに書いたもの。
//
// PR&R との違い:
// - Settle では緩和しない。Report が見つけた最短路の最後の辺 (x, t) だけを Try で緩和する。
// - Try は、x が s から確定していて t が未確定のときだけ、辺 (x, t) を緩和する。
//   Initial Report からは、辺 e = (s,u) が候補 t を出したとき、t = u なら (s,u) を、
//   そうでなければ P[u,t] を x として (x,t) を緩和する。Additional Report からは t を
//   伝えるときに (P[u,t], t) を緩和する。同じ辺を何度も緩和しないよう、source の辺ごとに
//   最後に緩和した辺を cache に持つ (Additional Report は cache を見ない)。
// - Offer の鍵は (距離, ホップ数, 頂点番号, 直前の頂点) の辞書式。距離の対が同じで
//   直前の頂点だけが違う候補を区別する。
namespace prr_dp_detail {

constexpr i64 INF_DIST = i64(4e18);

struct Entry {
    i64 d;
    int v;
    int pred;
    int next;
    int prev;
    uint16_t hop;
};

[[gnu::always_inline]] inline bool key_less(i64 d1, uint16_t h1, int v1, int p1, i64 d2,
                                            uint16_t h2, int v2, int p2) {
    if (d1 != d2) return d1 < d2;
    if (h1 != h2) return h1 < h2;
    if (v1 != v2) return v1 < v2;
    return p1 < p2;
}

}  // namespace prr_dp_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace prr_dp_detail;
    const int m = (int)edges.size();
    const size_t nn = (size_t)n * n;

    vector<int> ostart(n + 1, 0);
    for (auto &e : edges) ++ostart[(int)e[0] + 1];
    for (int v = 0; v < n; ++v) ostart[v + 1] += ostart[v];
    vector<int> oto(m), etail(m);
    vector<i64> ow(m);  // 重みは CSR の位置で引く。辺の番号とは違う
    {
        vector<int> pos(ostart.begin(), ostart.end() - 1);
        for (int e = 0; e < m; ++e) {
            const int p = pos[edges[e][0]]++;
            oto[p] = (int)edges[e][1];
            etail[p] = (int)edges[e][0];
            ow[p] = edges[e][2];
        }
    }

    vector<i64> dist(nn, INF_DIST);
    vector<uint16_t> hop(nn, 0);
    const int wpr = (n + 63) / 64;
    vector<u64> settled((size_t)n * wpr, 0);
    vector<int> succ(nn, -1);
    vector<int> pe(nn, -1);
    vector<int> Lv(nn, 0), Llen(n, 0);
    vector<int> Chead(nn, -1), Cnext(nn, -1);
    vector<int> cache(m, -1);  // 辺の位置。source の辺ごとに、最後に緩和した辺

    vector<int> hhead(n, -1), pos(nn, -1);
    vector<Entry> pool;
    pool.reserve(1024);
    int freelist = -1;

    auto is_settled = [&](int s, int v) {
        return (settled[(size_t)s * wpr + (v >> 6)] >> (v & 63)) & 1;
    };

    auto h_remove = [&](int s, int t) {
        const size_t i = (size_t)s * n + t;
        const int id = pos[i];
        if (id < 0) return;
        pos[i] = -1;
        const int nx = pool[id].next, pv = pool[id].prev;
        if (pv >= 0) pool[pv].next = nx;
        else hhead[s] = nx;
        if (nx >= 0) pool[nx].prev = pv;
        pool[id].next = freelist;
        freelist = id;
    };

    auto h_push = [&](int s, i64 d, uint16_t h, int v, int pred) {
        int id = freelist;
        if (id < 0) {
            id = (int)pool.size();
            pool.push_back(Entry{});
        } else {
            freelist = pool[id].next;
        }
        Entry &e = pool[id];
        e.d = d, e.hop = h, e.v = v, e.pred = pred;
        e.prev = -1, e.next = hhead[s];
        if (hhead[s] >= 0) pool[hhead[s]].prev = id;
        hhead[s] = id;
        pos[(size_t)s * n + v] = id;
    };

    vector<int> Q;
    Q.reserve(4 * n + 16);
    vector<unsigned char> qin(n, 0), alive(n, 1);

    auto offer = [&](int s, int v) {
        if (!alive[s]) return;
        const size_t i = (size_t)s * n + v;
        const i64 d = dist[i];
        if (d == INF_DIST) return;
        if (is_settled(s, v)) return;
        const uint16_t h = hop[i];
        const int pred = pe[i] >= 0 ? etail[pe[i]] : -1;
        const int top = hhead[s];
        if (top >= 0) {
            const Entry &tp = pool[top];
            if (!key_less(d, h, v, pred, tp.d, tp.hop, tp.v, tp.pred)) return;
        }
        h_remove(s, v);
        h_push(s, d, h, v, pred);
        if (!qin[s]) qin[s] = 1, Q.push_back(s);
    };

    auto relax = [&](int s, int x, int t, int ep) {
        const size_t base = (size_t)s * n;
        const size_t j = base + t;
        const i64 nd = dist[base + x] + ow[ep];
        const uint16_t nh = hop[base + x] + 1;
        const int cur_pred = pe[j] >= 0 ? etail[pe[j]] : -1;
        if (nd < dist[j] || (nd == dist[j] && (nh < hop[j] || (nh == hop[j] && x < cur_pred)))) {
            dist[j] = nd;
            hop[j] = nh;
            pe[j] = ep;
            succ[j] = (s == x ? t : succ[base + x]);
        }
    };

    // Try: x が s から確定していて t が未確定のときだけ緩和し、Offer する。
    // e >= 0 のときは source の辺 e の cache を見て、同じ辺なら緩和を飛ばす。
    auto try_relax = [&](int s, int x, int t, int e, int ep) {
        if (!is_settled(s, x) || is_settled(s, t)) return;
        if (e < 0 || cache[e] != ep) {
            relax(s, x, t, ep);
            if (e >= 0) cache[e] = ep;
        }
        offer(s, t);
    };

    auto settle = [&](int s, int x) {
        settled[(size_t)s * wpr + (x >> 6)] |= u64(1) << (x & 63);
        assert(Llen[s] < n);
        const size_t base = (size_t)s * n;
        Lv[base + Llen[s]++] = x;
        if (s != x) {
            const int u = succ[base + x];
            const int id = s * n + x;
            Cnext[id] = Chead[(size_t)x * n + u];
            Chead[(size_t)x * n + u] = id;
        }
        while (hhead[s] >= 0 && is_settled(s, pool[hhead[s]].v)) {
            const int id = hhead[s];
            hhead[s] = pool[id].next;
            if (hhead[s] >= 0) pool[hhead[s]].prev = -1;
            pos[(size_t)s * n + pool[id].v] = -1;
            pool[id].next = freelist;
            freelist = id;
        }
    };

    for (int s = 0; s < n; ++s) {
        dist[(size_t)s * n + s] = 0;
        settle(s, s);
    }

    vector<int> ptr(m, 0), cand(m, -1), candep(m, -1);
    // 辺 i = (s,u) の候補 t と、その候補の最後の辺の位置 ep。t = u なら辺 i 自身。
    // t は u の確定済みの列の頂点なので P[u,t] とその辺は変わらず、ep を覚えておける。
    auto first_unsettled = [&](int s, int i, int &ep) {
        int v = cand[i];
        if (v >= 0 && !is_settled(s, v)) {
            ep = candep[i];
            return v;
        }
        const int u = oto[i];
        const int len = Llen[u];
        const int *row = Lv.data() + (size_t)u * n;
        int &p = ptr[i];
        while (p < len && is_settled(s, row[p])) ++p;
        v = (p < len) ? row[p] : -1;
        cand[i] = v;
        if (v >= 0) {
            ep = (v == u) ? i : pe[(size_t)u * n + v];
            candep[i] = ep;
        }
        return v;
    };
    vector<int> active(n), next_active;
    for (int s = 0; s < n; ++s) active[s] = s;

    for (int r = 1; r < n && !active.empty(); ++r) {
        // Initial Report
        for (int s : active) {
            for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                const int u = oto[i];
                int ep;
                const int t = first_unsettled(s, i, ep);
                if (t >= 0) {
                    try_relax(s, t == u ? s : etail[ep], t, i, ep);
                } else if (hhead[u] >= 0) {
                    // H[u] の top も候補 t になる。同じ規則で Try に渡す。
                    const int ht = pool[hhead[u]].v;
                    const int hep = pe[(size_t)u * n + ht];
                    try_relax(s, etail[hep], ht, i, hep);
                }
            }
        }
        // Additional Report
        while (!Q.empty()) {
            const int u = Q.back();
            Q.pop_back();
            qin[u] = 0;
            if (hhead[u] < 0) continue;
            const int t = pool[hhead[u]].v;
            const int ep = pe[(size_t)u * n + t];
            const int x = etail[ep];
            for (int id = Chead[(size_t)x * n + u]; id >= 0; id = Cnext[id]) {
                const int s = id / n;
                if (alive[s]) try_relax(s, x, t, -1, ep);
            }
        }
        next_active.clear();
        for (int s : active) {
            if (hhead[s] < 0) {
                alive[s] = 0;
                continue;
            }
            settle(s, pool[hhead[s]].v);
            next_active.push_back(s);
        }
        active.swap(next_active);
    }

    for (size_t i = 0; i < nn; ++i)
        if (dist[i] == INF_DIST) dist[i] = APSP_UNREACHABLE;
    return dist;
}
