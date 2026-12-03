// harness: 各提出が定義する run(N, mod, A) を計測する。
// yosupo "Characteristic Polynomial" 形式の I/O に、法 mod を足した形。
#include "pj.hpp"
#include "common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/naive.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
    cin.tie(0);
    ios::sync_with_stdio(false);
    int N;
    u32 MOD;
    cin >> N >> MOD;
    vector<vector<u32>> M(N, vector<u32>(N));
    for (auto& row : M) for (auto& x : row) cin >> x;

    constexpr int REPEAT = 1;
    uint64_t best_ns = ~uint64_t(0);
    vector<u32> result;

    for (int rep = 0; rep < REPEAT; ++rep) {
        auto t0 = chrono::steady_clock::now();
        auto r = run(N, MOD, M);
        auto t1 = chrono::steady_clock::now();
        result = std::move(r);
        auto ns = (uint64_t)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
        if (ns < best_ns) best_ns = ns;
    }

    for (int i = 0; i <= N; ++i) {
        cout << result[i];
        cout << (i == N ? '\n' : ' ');
    }
    report_metrics((long long)best_ns);
    return 0;
}
