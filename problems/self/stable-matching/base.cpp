// harness: 提出が定義する run(n, pref_a, pref_b) を計測する。
// 入力は 1 行目の n、続いて A の n 行 (n 個ずつ)、続いて B の n 行。番号は 0 始まり。
// 出力は A の i の相手を 1 行 1 個 (i の順)。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
    FastScanner in;
    const int n = in.next_i32();
    vector<vector<int>> pref_a(n, vector<int>(n)), pref_b(n, vector<int>(n));
    for (auto &row : pref_a)
        for (auto &x : row) x = in.next_i32();
    for (auto &row : pref_b)
        for (auto &x : row) x = in.next_i32();

    vector<int> res;
    auto t0 = chrono::steady_clock::now();
    res = run(n, pref_a, pref_b);
    auto t1 = chrono::steady_clock::now();

    if ((int)res.size() != n) {
        fprintf(stderr, "run returned %d values, expected %d\n", (int)res.size(), n);
        return 1;
    }
    print_all(res);
    report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
