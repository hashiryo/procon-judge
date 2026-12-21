#pragma once
// pj testdata crosscheck の愚直解。各区間の部分集合をすべて試し、互いに重ならないもののうち
// 最大の大きさを数える。小さい入力 (seed 1000 以上、n <= 10) だけを想定する。
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  assert(n <= 14);
  std::vector<std::pair<long long, long long>> live;
  std::vector<int> res;
  res.reserve(ops.size());
  for (const auto& op : ops) {
    const std::pair<long long, long long> key = {op.l, op.r};
    if (op.type == 1) {
      live.push_back(key);
    } else {
      auto it = std::find(live.begin(), live.end(), key);
      assert(it != live.end());
      live.erase(it);
    }
    const int m = (int)live.size();
    int best = 0;
    for (int s = 0; s < (1 << m); ++s) {
      const int pc = __builtin_popcount((unsigned)s);
      if (pc <= best) continue;
      bool ok = true;
      for (int i = 0; i < m && ok; ++i)
        if (s >> i & 1)
          for (int j = i + 1; j < m; ++j)
            if (s >> j & 1)
              if (!(live[i].second <= live[j].first || live[j].second <= live[i].first)) ok = false;
      if (ok) best = pc;
    }
    res.push_back(best);
  }
  return res;
}
