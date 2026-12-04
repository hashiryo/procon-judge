#pragma once
#include "../common.hpp"
#include <cassert>

// 論文 (arXiv 2612.03886) 5.2 節の塊 (B = 32) と辺のキャッシュを使う版。
//
// D と H を持たず、L[s] に確定した頂点と鍵 (距離, ホップ数, 頂点) を並べる。辺 e = (s,u) は
// 最初の未確定の頂点の候補 κ(u,v) + (w,1) を 1 つキャッシュし、その頂点が s から確定するまで使う。
//
// Run: source s ごとに、見えている候補の最小が、未了の隣の下限 (L[u] の末尾の鍵 + (w,1)) 以下なら、
// それを確定して同じ s を続ける。下限に負けたら、その s はこの塊では Report に回す。
// Report: |L[s]| が小さい順に、参与者どうしの NotFound の辺の上で候補を後ろ向きに伝播させて
// κ_s* を出し、1 頂点確定する。
namespace rr_blocked_detail {

constexpr i64 INF_DIST = i64(4e18);
constexpr int BLOCK = 32;

[[gnu::always_inline]] inline bool key_less(i64 d1, int h1, int v1, i64 d2, int h2, int v2) {
    if (d1 != d2) return d1 < d2;
    if (h1 != h2) return h1 < h2;
    return v1 < v2;
}

struct Key {
    i64 d;
    int hop;
    int v;
    [[gnu::always_inline]] bool exists() const { return d != INF_DIST; }
};

}  // namespace rr_blocked_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace rr_blocked_detail;
    const int m = (int)edges.size();
    const size_t nn = (size_t)n * n;

    vector<int> ostart(n + 1, 0);
    for (auto &e : edges) ++ostart[(int)e[0] + 1];
    for (int v = 0; v < n; ++v) ostart[v + 1] += ostart[v];
    vector<int> oto(m), oid(m);
    {
        vector<int> pos(ostart.begin(), ostart.end() - 1);
        for (int e = 0; e < m; ++e) {
            const int p = pos[edges[e][0]]++;
            oto[p] = (int)edges[e][1], oid[p] = e;
        }
    }
    vector<i64> w(m);
    for (int e = 0; e < m; ++e) w[e] = edges[e][2];

    // L[s]: 確定した頂点の番号と鍵。並びは鍵の増加順。
    vector<int> Lv(nn, 0), Lh(nn, 0);
    vector<i64> Ld(nn, INF_DIST);
    vector<int> Llen(n, 0);
    const int wpr = (n + 63) / 64;
    vector<u64> settled((size_t)n * wpr, 0);
    vector<unsigned char> alive(n, 1);
    vector<int> cursor(m, 0), cached_v(m, -1);
    vector<i64> cached_d(m, INF_DIST);
    vector<int> cached_h(m, 0);

    auto is_settled = [&](int s, int v) {
        return (settled[(size_t)s * wpr + (v >> 6)] >> (v & 63)) & 1;
    };

    auto append = [&](int s, Key k) {
        if (!k.exists()) {
            alive[s] = 0;
            return;
        }
        assert(Llen[s] < n);  // 同じ source で n 個を超えて確定することはない
        const size_t i = (size_t)s * n + Llen[s]++;
        Lv[i] = k.v, Ld[i] = k.d, Lh[i] = k.hop;
        settled[(size_t)s * wpr + (k.v >> 6)] |= u64(1) << (k.v & 63);
    };

    // 辺 e = (s,u) の候補。キャッシュした頂点がまだ s から未確定なら、それが L[u] で最初の未確定。
    auto edge_candidate = [&](int s, int e) -> Key {
        const int u = (int)edges[e][1];  // 行き先。oto は CSR の順なので、辺の番号では引けない
        if (cached_v[e] >= 0 && !is_settled(s, cached_v[e]))
            return {cached_d[e], cached_h[e], cached_v[e]};
        int &r = cursor[e];
        const int len = Llen[u];
        const size_t base = (size_t)u * n;
        while (r < len && is_settled(s, Lv[base + r])) ++r;
        if (r == len) {
            cached_v[e] = -1;
            return {INF_DIST, 0, 0};
        }
        cached_v[e] = Lv[base + r], cached_d[e] = Ld[base + r] + w[e], cached_h[e] = Lh[base + r] + 1;
        return {cached_d[e], cached_h[e], cached_v[e]};
    };

    for (int s = 0; s < n; ++s) append(s, {0, 0, s});

    // 塊の Report で使う、隣ごとの待ち辺の連結リスト。
    vector<int> waiting_first(n, -1), waiting_next(m, -1);
    vector<unsigned char> queued(n, 0);
    vector<Key> best(n);
    vector<int> stalled, participants, worklist;

    for (int begin = 1; begin < n; begin += BLOCK) {
        const int end = std::min(n, begin + BLOCK);
        stalled.clear();

        // Run: 近所だけで確定できる間は、同じ source を続ける。
        for (int s = 0; s < n; ++s) {
            while (alive[s] && Llen[s] < end) {
                Key visible{INF_DIST, 0, 0}, lower{INF_DIST, 0, 0};
                bool has_unknown = false;
                for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                    const int e = oid[i];
                    const Key cand = edge_candidate(s, e);
                    if (cand.exists()) {
                        if (!visible.exists() || key_less(cand.d, cand.hop, cand.v, visible.d, visible.hop, visible.v))
                            visible = cand;
                    } else if (alive[oto[i]]) {
                        has_unknown = true;
                        // 下限は κ(u, L[u].back()) + (w,1)。三つ組の頂点は L[u].back() の頂点。
                        const size_t j = (size_t)oto[i] * n + Llen[oto[i]] - 1;
                        const i64 ld = Ld[j] + w[e];
                        const int lh = Lh[j] + 1, lv = Lv[j];
                        if (!lower.exists() || key_less(ld, lh, lv, lower.d, lower.hop, lower.v))
                            lower = {ld, lh, lv};
                    }
                }
                if (has_unknown && (!visible.exists() || key_less(lower.d, lower.hop, lower.v, visible.d, visible.hop, visible.v))) {
                    stalled.push_back(s);
                    break;
                }
                append(s, visible);
            }
        }

        // Report: |L[s]| = rank の参与者どうしで、NotFound の辺の上を候補が伝わる。
        for (int rank = begin; rank < end && !stalled.empty(); ++rank) {
            participants.clear();
            for (int s : stalled) {
                if (alive[s] && Llen[s] == rank) {
                    participants.push_back(s);
                    waiting_first[s] = -1;
                }
            }
            if (participants.empty()) continue;
            for (int s : participants) {
                Key visible{INF_DIST, 0, 0};
                for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                    const int e = oid[i];
                    const int u = oto[i];
                    const Key cand = edge_candidate(s, e);
                    if (cand.exists()) {
                        if (!visible.exists() || key_less(cand.d, cand.hop, cand.v, visible.d, visible.hop, visible.v))
                            visible = cand;
                    } else if (alive[u]) {
                        // 未了の隣 u は同じ rank の参与者なので、u の κ_u* が出れば伝わる。
                        waiting_next[e] = waiting_first[u];
                        waiting_first[u] = e;
                    }
                }
                best[s] = visible;
            }
            worklist.clear();
            for (int s : participants) {
                if (waiting_first[s] >= 0 && best[s].exists() && !queued[s]) {
                    queued[s] = 1;
                    worklist.push_back(s);
                }
            }
            while (!worklist.empty()) {
                const int u = worklist.back();
                worklist.pop_back();
                queued[u] = 0;
                const Key next = best[u];
                for (int e = waiting_first[u]; e >= 0; e = waiting_next[e]) {
                    const int s = (int)edges[e][0];
                    const Key cand{next.d + w[e], next.hop + 1, next.v};
                    if (!best[s].exists() || key_less(cand.d, cand.hop, cand.v, best[s].d, best[s].hop, best[s].v)) {
                        best[s] = cand;
                        if (waiting_first[s] >= 0 && !queued[s]) {
                            queued[s] = 1;
                            worklist.push_back(s);
                        }
                    }
                }
            }
            for (int s : participants) append(s, best[s]);
        }
    }

    vector<i64> result(nn, APSP_UNREACHABLE);
    for (int s = 0; s < n; ++s) {
        const size_t base = (size_t)s * n;
        i64 *row = result.data() + base;
        for (int r = 0; r < Llen[s]; ++r) row[Lv[base + r]] = Ld[base + r];
    }
    return result;
}
