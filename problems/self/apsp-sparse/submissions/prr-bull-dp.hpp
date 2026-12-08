#pragma once
#include "../common.hpp"
#include <cassert>
#include <cstdint>

// 論文: "Pruned Report-and-Run: An Optimal APSP Algorithm under the Path-Comparison Model"
// (Kawarabayashi、Kohara、Masuda、arXiv 2612.10885)。6.2 節の Bulldoze と 6.3 節の
// Double-Pruned を合わせた Bull+DP を、非負の整数の重み向けに書いたもの。
//
// Bulldoze 段の候補も、Initial Report と同じ規則で、x が s から確定しているときだけ
// 辺 (x,t) を緩和し (source の辺ごとの cache で同じ辺の緩和を飛ばす)、そのあとで鍵を比べる。
// 鍵は (距離, ホップ数, 頂点番号, 直前の頂点)。Report-and-Run 段は Double-Pruned の
// Report を、|L[s]| が最小の source の集合 A に絞って回す。
namespace prr_bull_dp_detail {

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

}  // namespace prr_bull_dp_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace prr_bull_dp_detail;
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
    vector<int> cache(m, -1);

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
    vector<unsigned char> qin(n, 0), finished(n, 0), inA(n, 0);

    auto offer = [&](int s, int v) {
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
    vector<int> unfinished(n);
    for (int s = 0; s < n; ++s) unfinished[s] = s;
    int remaining = n;

    vector<int> A;
    while (remaining > 0) {
        // Bulldoze 段: 候補ごとにガードつきの緩和と cache の更新をしてから鍵を比べる。
        for (int s : unfinished) {
            if (finished[s]) continue;
            while (true) {
                int best_v = -1;
                i64 best_d = 0;
                uint16_t best_h = 0;
                int best_p = 0;
                bool all_done = true, any_notfound = false, any_found = false;
                for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                    const int u = oto[i];
                    int ep;
                    const int t = first_unsettled(s, i, ep);
                    if (t >= 0) {
                        all_done = false;
                        const int x = (t == u ? s : etail[ep]);
                        if (!is_settled(s, x)) continue;  // 緩和できない候補は比べない
                        if (cache[i] != ep) {
                            relax(s, x, t, ep);
                            cache[i] = ep;
                        }
                        any_found = true;
                        const size_t j = (size_t)s * n + t;
                        const int pr = etail[pe[j]];
                        if (best_v < 0 ||
                            key_less(dist[j], hop[j], t, pr, best_d, best_h, best_v, best_p)) {
                            best_v = t, best_d = dist[j], best_h = hop[j], best_p = pr;
                        }
                    } else if (!finished[u]) {
                        all_done = false;
                        any_notfound = true;
                    }
                }
                if (all_done) {
                    finished[s] = 1, --remaining;
                    break;
                }
                if (any_notfound || !any_found) break;
                settle(s, best_v);
            }
        }
        if (remaining == 0) break;

        // Report-and-Run 段
        int r = n + 1;
        for (int s : unfinished)
            if (!finished[s] && Llen[s] < r) r = Llen[s];
        A.clear();
        for (int s : unfinished) {
            if (finished[s] || Llen[s] != r) continue;
            A.push_back(s);
            inA[s] = 1;
        }
        for (int s : A) {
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
                if (inA[s]) try_relax(s, x, t, -1, ep);
            }
        }
        for (int s : A) {
            inA[s] = 0;
            if (hhead[s] >= 0) {
                settle(s, pool[hhead[s]].v);
            } else {
                finished[s] = 1, --remaining;
            }
        }
    }

    for (size_t i = 0; i < nn; ++i)
        if (dist[i] == INF_DIST) dist[i] = APSP_UNREACHABLE;
    return dist;
}
