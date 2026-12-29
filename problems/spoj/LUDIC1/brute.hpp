#pragma once
// 愚直解。列を作り直しながら Ludic 数を求める。N が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const vector<u32> &ns;
  vector<u32> ans;
  Solver(const vector<u32> &ns) : ns(ns) {}

  void run() {
    const u32 m = *max_element(ns.begin(), ns.end());
    vector<u32> a, ludic = {1};
    for (u32 x = 2; x <= m; ++x) a.push_back(x);
    while (!a.empty()) {
      const u32 L = a[0];
      ludic.push_back(L);
      vector<u32> next;
      for (size_t i = 0; i < a.size(); ++i)
        if (i % L) next.push_back(a[i]);
      a.swap(next);
    }
    for (const u32 n : ns) ans.push_back(upper_bound(ludic.begin(), ludic.end(), n) - ludic.begin());
  }

  const vector<u32> &answer() const { return ans; }
};
