#pragma once
#include "../common.hpp"
#include <cassert>
#include <cstdint>

// 論文: "Pruned Report-and-Run: An Optimal APSP Algorithm under the Path-Comparison Model"
// (Kawarabayashi、Kohara、Masuda、arXiv 2612.10885)。Algorithm 3 と 4 (PR&R) を、非負の
// 整数の重み向けに書いたもの。負の重みの前処理 (5.2 節) は入れていない。
//
// R&R の Additional Report は、H[u].top() が t に良くなったとき、u の入る辺を全部たどって
// 伝えていた。PR&R は x = P[u,t] を出し、C[x,u] (x への最短路の最初の辺が (s,u) である
// source s の列) にだけ伝える。次数を下げる変換が要らず、O(n(n + m)) 時間、O(n^2 + m) 記憶。
//
// 鍵は (距離, ホップ数, 頂点番号) の辞書式。辺をたどる足し算は (重み, 1) を成分ごとに足す。
// H[s] は削除つきのスタックで、双方向リストと、頂点ごとのノード番号の表 (無ければ -1) で持つ。
// Offer は top を下げるときだけ、t の古い項目を消して積み、s を Q に重複して積まない。
// C[x,u] は、s が x を確定したときに 1 回だけ s を積む。項目の番号を s * n + x にして、
// 次の項目の表を n^2 で持つ (行き先の頂点は番号から割る)。
namespace prr_basic_detail {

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

}  // namespace prr_basic_detail

inline vector<i64> run(int n, const vector<array<i64, 3>> &edges) {
    using namespace prr_basic_detail;
    const int m = (int)edges.size();
    const size_t nn = (size_t)n * n;

    // 出る辺の CSR。ptr は CSR の位置で引く。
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
    vector<int> succ(nn, -1);  // S[s,t]: s から t への道の 2 番目の頂点
    vector<int> pe(nn, -1);    // P[s,t] を辺の位置で持つ。tail が P[s,t]
    vector<int> Lv(nn, 0), Llen(n, 0);
    vector<int> Chead(nn, -1), Cnext(nn, -1);

    // H: 削除つきのスタック。hhead[s] が先頭 (top)、pos[s*n+t] が t の項目の番号。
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
    vector<unsigned char> qin(n, 0), alive(n, 1);

    auto offer = [&](int s, int v) {
        if (!alive[s]) return;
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
        assert(Llen[s] < n);  // 同じ source で n 個を超えて確定することはない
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
    vector<int> active(n), next_active;
    // 辺 i = (s,u) で、L[u] の s から未確定の最初の頂点。キャッシュした頂点がまだ未確定なら
    // Lv を読み直さない (rr-blocked と同じ工夫)。ptr は確定した頂点を飛ばすだけ進む。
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
    for (int s = 0; s < n; ++s) active[s] = s;

    for (int r = 1; r < n && !active.empty(); ++r) {
        // Initial Report: 生きている source の出る辺を走査する。
        for (int s : active) {
            for (int i = ostart[s]; i < ostart[s + 1]; ++i) {
                const int u = oto[i];
                const int v = first_unsettled(s, i);
                if (v >= 0) offer(s, v);
                else if (hhead[u] >= 0) offer(s, pool[hhead[u]].v);
            }
        }
        // Additional Report: 改善した source u の top t を、C[P[u,t], u] にだけ伝える。
        while (!Q.empty()) {
            const int u = Q.back();
            Q.pop_back();
            qin[u] = 0;
            if (hhead[u] < 0) continue;
            const int t = pool[hhead[u]].v;
            const int x = etail[pe[(size_t)u * n + t]];
            for (int id = Chead[(size_t)x * n + u]; id >= 0; id = Cnext[id]) {
                offer(id / n, t);
            }
        }
        // Run: 各 source が 1 頂点ずつ確定する。H が空の source は到達できる頂点を
        // すべて確定したので、以後は走査しない。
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
