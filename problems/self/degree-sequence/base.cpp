// harness: 提出が定義する build(n, deg) を計測する。
// 入力は 1 行目の n、続いて n 行の次数 (判定サイトの形に合わせて 1 行 1 個)。
// 出力は、作れなければ -1、作れれば辺の数を 1 行に出し、続いて 1 行 1 本で「u v」(頂点は 0 始まり)。
// 期待出力は参照実装が作り、checker.cpp が提出の辺の単純さと次数を確かめる。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
    FastScanner in;
    const int n = in.next_i32();
    vector<int> deg(n);
    for (auto &d : deg) d = in.next_i32();

    optional<vector<array<int, 2>>> es;
    auto t0 = chrono::steady_clock::now();
    es = build(n, deg);
    auto t1 = chrono::steady_clock::now();

    if (!es) {
        puts("-1");
    } else {
        printf("%d\n", (int)es->size());
        for (auto &e : *es) printf("%d %d\n", e[0], e[1]);
    }
    report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
