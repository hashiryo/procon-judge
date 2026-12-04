// harness: 各提出が定義する run(n, edges) を計測する。
// 入力は 1 行目の n と m、続いて m 行の有向辺 (u, v, w)。重みは 0 以上 10^9 以下の整数。
// run の戻り値 (n * n 個の距離、届かない組は -1) から、計測区間の外で短い要約を出す。
// 要約は、届く組の距離の和 (u64 で回り込む)、届かない組の数、添字を混ぜたハッシュ。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/dijkstra-pq.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
    FastScanner in;
    const int n = in.next_i32();
    const int m = in.next_i32();
    vector<array<i64, 3>> edges(m);
    for (auto &e : edges) {
        e[0] = in.next_i32();
        e[1] = in.next_i32();
        e[2] = in.next_int();
    }

    constexpr int REPEAT = 1;
    uint64_t best_ns = ~uint64_t(0);
    vector<i64> result;

    for (int rep = 0; rep < REPEAT; ++rep) {
        auto t0 = chrono::steady_clock::now();
        auto r = run(n, edges);
        auto t1 = chrono::steady_clock::now();
        result = std::move(r);
        auto ns = (uint64_t)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
        if (ns < best_ns) best_ns = ns;
    }

    const i64 want = (i64)n * n;
    if ((i64)result.size() != want) {
        fprintf(stderr, "run returned %lld values, expected %lld\n", (long long)result.size(),
                (long long)want);
        return 1;
    }

    u64 sum = 0, hash = 0x243F6A8885A308D3ULL;
    i64 unreachable = 0;
    for (i64 i = 0; i < want; ++i) {
        const i64 d = result[i];
        if (d == APSP_UNREACHABLE) {
            ++unreachable;
            continue;
        }
        sum += (u64)d;
        hash = (hash ^ (u64)d) * 0x100000001B3ULL + (u64)i * 0x9E3779B97F4A7C15ULL;
    }
    printf("%llu %lld %llu\n", (unsigned long long)sum, (long long)unreachable, (unsigned long long)hash);
    report_metrics((long long)best_ns);
    return 0;
}
