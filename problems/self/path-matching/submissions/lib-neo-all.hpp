#pragma once
// NeoLibrary のパス上のマッチング (neo/algo/optimize/matching/path_matching.hpp) で、すべての k の答えを求めて
// k 番目を返す形。1 つの k だけなら lib-neo.hpp の打ち切る形のほうが速い (k が大きいとき)。
#include <vector>
#include "pj.hpp"
#include "neo/algo/optimize/matching/path_matching.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() { ans = max_sum_disjoint_subarrays(a)[k]; }
 long long answer() const { return ans; }
};
