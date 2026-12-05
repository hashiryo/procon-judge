// harness: 提出が定義する run(t, n, es, w) を計測する。
// 入力は 1 行目の T、次の行の N と M、続いて M 行の u v w (頂点は 1 始まり、辺は 0 始まりに直して渡す)。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
    FastScanner in;
    const int t = in.next_i32();
    const int n = in.next_i32();
    const int m = in.next_i32();
    vector<array<int, 2>> es(m);
    vector<long long> w(m);
    for (int i = 0; i < m; ++i) {
        es[i][0] = in.next_i32() - 1;
        es[i][1] = in.next_i32() - 1;
        w[i] = in.next_int();
    }

    long long ans;
    auto t0 = chrono::steady_clock::now();
    ans = run(t, n, es, w);
    auto t1 = chrono::steady_clock::now();

    printf("%lld\n", ans);
    report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
