#pragma once
// NeoLibrary のパス上のマッチング (neo/algo/optimize/matching/path_matching.hpp) の部分配列版。
// k を 1 つだけ聞く形で、n - k 回の操作で打ち切る。
#include <vector>
#include "pj.hpp"
#include "neo/algo/optimize/matching/path_matching.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() { ans = max_sum_disjoint_subarrays(a, k); }
 long long answer() const { return ans; }
};
