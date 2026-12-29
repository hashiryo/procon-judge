#pragma once
// 愚直解。最小素因数を篩で求めて足す。N が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const vector<u64> &ns;
  vector<u64> ans;
  Solver(const vector<u64> &ns) : ns(ns) {}

  void run() {
    const u64 m = ns.empty() ? 0 : *max_element(ns.begin(), ns.end());
    vector<u32> lpf(m + 1, 0);
    vector<u64> sum(m + 1, 0);
    for (u64 i = 2; i <= m; ++i) {
      if (!lpf[i])
        for (u64 j = i; j <= m; j += i)
          if (!lpf[j]) lpf[j] = i;
      sum[i] = sum[i - 1] + lpf[i];
    }
    for (const u64 n : ns) ans.push_back(sum[n]);
  }

  const vector<u64> &answer() const { return ans; }
};
