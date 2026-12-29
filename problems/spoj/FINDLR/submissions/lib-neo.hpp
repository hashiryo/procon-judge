#pragma once
// NeoLibrary の reeds_sloane で 2K 項を満たす最短の漸化式を求め、a_{2K} を計算する。
// 長さ K の漸化式があるので最短の長さも K 以下で、2K 項に合う長さ K 以下の漸化式は、どれも次の項を同じ値にする。
#include "neo/algo/compute/poly/reeds_sloane.hpp"

struct Solver {
  const vector<Case> &cases;
  vector<u32> ans;
  Solver(const vector<Case> &cases) : cases(cases) {}

  void run() {
    ans.reserve(cases.size());
    for (const Case &c : cases) {
      const vector<u32> f = reeds_sloane(c.a, c.m);
      u64 v = 0;
      for (size_t i = 0; i < f.size(); ++i) v = (v + (u64)f[i] * c.a[c.a.size() - 1 - i]) % c.m;
      ans.push_back(v);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
