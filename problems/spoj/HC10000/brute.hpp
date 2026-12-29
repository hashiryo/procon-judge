#pragma once
// 愚直解。列を直接作る。n が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const vector<u64> &ns;
  vector<u64> ans;
  Solver(const vector<u64> &ns) : ns(ns) {}

  void run() {
    const u64 m = max<u64>(3, *max_element(ns.begin(), ns.end()) + 1);
    vector<u32> a(m, 1);
    for (u64 i = 3; i < m; ++i) a[i] = a[a[i - 1]] + a[i - a[i - 1]];
    vector<u64> s(m, 0);
    for (u64 i = 1; i < m; ++i) s[i] = (s[i - 1] + a[i]) % 1000000000;
    for (const u64 n : ns) ans.push_back(s[n]);
  }

  const vector<u64> &answer() const { return ans; }
};
