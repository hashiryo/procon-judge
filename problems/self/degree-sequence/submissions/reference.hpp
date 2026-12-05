#pragma once
#include "../common.hpp"
#include <algorithm>
#include <functional>
#include <set>
#include <utility>
#include <vector>

// 参照実装。Erdős–Gallai の判定と Havel–Hakimi の構成を、NeoLibrary を使わずに書いたもの。
// 判定は、各 k について d_i >= k の個数を二分探索で出して接頭和から不等式を作る。
// 構成は、次数の多重集合から最大の頂点と次数の大きい順の相手を取り出す。
namespace reference_internal {
inline bool graphical(std::vector<int> d) {
    const int n = (int)d.size();
    long long sum = 0;
    for (const int x : d) {
        if (x < 0 || x >= n) return false;
        sum += x;
    }
    if (sum & 1) return false;
    std::sort(d.begin(), d.end(), std::greater<int>());
    std::vector<long long> p(n + 1, 0);
    for (int i = 0; i < n; ++i) p[i + 1] = p[i] + d[i];
    for (int k = 1; k <= n; ++k) {
        // d は降順なので、d_i >= k となる i は先頭の連続した区間。その長さを二分探索で出す。
        int lo = 0, hi = n;
        while (lo < hi) {
            const int mid = (lo + hi) / 2;
            if (d[mid] >= k) lo = mid + 1;
            else hi = mid;
        }
        const int cnt = lo;
        const long long tail = cnt > k ? (long long)k * (cnt - k) + (p[n] - p[cnt]) : p[n] - p[k];
        if ((long long)k * (k - 1) + tail < p[k]) return false;
    }
    return true;
}
}  // namespace reference_internal

inline std::optional<std::vector<std::array<int, 2>>> build(int n, const std::vector<int>& deg) {
    if (!reference_internal::graphical(deg)) return std::nullopt;
    std::set<std::pair<int, int>> s;  // (残りの次数, 頂点)。次数 0 の頂点は入れない
    for (int i = 0; i < n; ++i)
        if (deg[i] > 0) s.insert({deg[i], i});
    std::vector<std::array<int, 2>> es;
    std::vector<std::pair<int, int>> moved;
    while (!s.empty()) {
        auto it = std::prev(s.end());
        const auto [dv, v] = *it;
        s.erase(it);
        if ((int)s.size() < dv) return std::nullopt;
        moved.clear();
        for (int k = 0; k < dv; ++k) {
            auto jt = std::prev(s.end());
            const auto [du, u] = *jt;
            s.erase(jt);
            es.push_back({v, u});
            moved.push_back({du - 1, u});
        }
        for (const auto p : moved)
            if (p.first > 0) s.insert(p);
    }
    return es;
}
