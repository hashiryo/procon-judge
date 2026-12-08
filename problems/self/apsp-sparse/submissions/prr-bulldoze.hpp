#pragma once
#include "../common.hpp"
#include <cassert>
#include <cstdint>

// 論文: "Pruned Report-and-Run: An Optimal APSP Algorithm under the Path-Comparison Model"
// (Kawarabayashi、Kohara、Masuda、arXiv 2612.10885)。6.2 節の Bulldoze 変種を、非負の整数の
// 重み向けに書いたもの。PR&R の Algorithm 3 と 4 に、次の頂点が隣の確定済みの列 L だけで
// 決まる間は Report を呼ばずに確定を続ける段を足す。
//
// Bulldoze 段: source s の各出る辺 e = (s,u) を、L[u] で s から未確定の最初の頂点で
// Found、無くて u が finished なら Done、無くて u が未了なら NotFound に分ける。
// 全部 Done なら s を finished にする。NotFound が無ければ、Found の頂点のうち
// (D[s,v], v) の最小を確定して繰り返す。NotFound があれば止める。
//
// Report-and-Run 段: 未了の source のうち |L[s]| の最小を r とし、A = {|L[s]| = r} だけで
// Report を回す (Initial Report は A の出る辺だけ、Additional Report の Offer は C[x,u] ∩ A だけ)。
// そのあと A の各 source を 1 頂点確定するか、H が空なら finished にする。
namespace prr_bulldoze_detail {

constexpr i64 INF_DIST = i64(4e18);

struct Entry {
    i64 d;
    int v;
    int next;
    int prev;
    uint16_t hop;
};

[[gnu::always_inline]] inline bool key_less(i64 d1, uint16_t h1, int v1, i64 d2, uint16_t h2,
                                            int v2) {
    if (d1 != d2) return d1 < d2;
    if (h1 != h2) return h1 < h2;
    return v1 < v2;
}

}  // namespace prr_bulldoze_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace prr_bulldoze_detail;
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

    auto h_push = [&](int s, i64 d, uint16_t h, int v) {
        int id = freelist;
        if (id < 0) {
            id = (int)pool.size();
            pool.push_back(Entry{});
        } else {
            freelist = pool[id].next;
        }
        Entry &e = pool[id];
        e.d = d, e.hop = h, e.v = v;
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
        const int top = hhead[s];
        if (top >= 0) {
            const Entry &tp = pool[top];
            if (!key_less(d, h, v, tp.d, tp.hop, tp.v)) return;
        }
        h_remove(s, v);
        h_push(s, d, h, v);
        if (!qin[s]) qin[s] = 1, Q.push_back(s);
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
        const i64 d = dist[base + x];
        const uint16_t nh = hop[base + x] + 1;
        for (int i = ostart[x]; i < ostart[x + 1]; ++i) {
            const int t = oto[i];
            const size_t j = base + t;
            if (is_settled(s, t)) continue;
            const i64 nd = d + ow[i];
            const int cur_pred = pe[j] >= 0 ? etail[pe[j]] : -1;
            if (nd < dist[j] ||
                (nd == dist[j] && (nh < hop[j] || (nh == hop[j] && x < cur_pred)))) {
                dist[j] = nd;
                hop[j] = nh;
                pe[j] = i;
                succ[j] = (s == x ? t : succ[base + x]);
            }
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

    vector<int> ptr(m, 0), cand(m, -1);
    // 辺 i = (s,u) で、L[u] の s から未確定の最初の頂点 (無ければ -1)。
    // キャッシュした頂点がまだ未確定なら Lv を読み直さない。
    auto first_unsettled = [&](int s, int i) {
        int v = cand[i];
        if (v >= 0 && !is_settled(s, v)) return v;
        const int u = oto[i];
        const int len = Llen[u];
        const int *row = Lv.data() + (size_t)u * n;
        int &p = ptr[i];
        while (p < len && is_settled(s, row[p])) ++p;
        v = (p < len) ? row[p] : -1;
        cand[i] = v;
        return v;
    };
    vector<int> unfinished(n);
    for (int s = 0; s < n; ++s) unfinished[s] = s;
    int remaining = n;

    vector<int> A;
    while (remaining > 0) {
        // Bulldoze 段: 隣の確定済みの列だけで次の頂点が決まる間は、Report を呼ばない。
        for (int s : unfinished) {
            if (finished[s]) continue;
            while (true) {
                int best_v = -1;
                i64 best_d = 0;
                uint16_t best_h = 0;
                bool all_done = true, any_notfound = false, any_found = false;
                for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                    const int u = oto[i];
                    const int v = first_unsettled(s, i);
                    if (v >= 0) {
                        all_done = false;
                        any_found = true;
                        const size_t j = (size_t)s * n + v;
                        if (best_v < 0 || key_less(dist[j], hop[j], v, best_d, best_h, best_v)) {
                            best_v = v, best_d = dist[j], best_h = hop[j];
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

        // Report-and-Run 段: |L[s]| = r の A だけで Report を回し、A を 1 つずつ進める。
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
                const int v = first_unsettled(s, i);
                if (v >= 0) offer(s, v);
                else if (hhead[u] >= 0) offer(s, pool[hhead[u]].v);
            }
        }
        while (!Q.empty()) {
            const int u = Q.back();
            Q.pop_back();
            qin[u] = 0;
            if (hhead[u] < 0) continue;
            const int t = pool[hhead[u]].v;
            const int x = etail[pe[(size_t)u * n + t]];
            for (int id = Chead[(size_t)x * n + u]; id >= 0; id = Cnext[id]) {
                const int s = id / n;
                if (inA[s]) offer(s, t);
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
