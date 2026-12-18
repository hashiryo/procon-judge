#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な Algorithm X。
// 列ごとにその列を覆う行の並びを持ち、覆われていない主の列のうち、選べる行がいちばん
// 少ない列 (MRV) を選んで、その列を覆う行を 1 つずつ試す。used[c] で覆われた列 (主と従の
// 両方) を覚える。dancing links もビット列も使わない。
#include <climits>
#include <vector>

inline long long solve(int primary, int secondary, const std::vector<std::vector<int>> &rows) {
  const int C = primary + secondary;
  std::vector<std::vector<int>> colrows(C);
  for (int i = 0; i < (int)rows.size(); ++i)
    for (int c : rows[i]) colrows[c].push_back(i);
  std::vector<char> used(C, 0);
  long long total = 0;
  auto dfs = [&](auto &&self, int rem) -> void {
    if (rem == 0) {
      ++total;
      return;
    }
    int best = -1, best_cnt = INT_MAX;
    for (int c = 0; c < primary; ++c) {
      if (used[c]) continue;
      int cnt = 0;
      for (int r : colrows[c]) {
        bool ok = true;
        for (int d : rows[r])
          if (used[d]) {
            ok = false;
            break;
          }
        if (ok) ++cnt;
      }
      if (cnt == 0) return;
      if (cnt < best_cnt) best_cnt = cnt, best = c;
    }
    for (int r : colrows[best]) {
      bool ok = true;
      int np = 0;
      for (int d : rows[r]) {
        if (used[d]) {
          ok = false;
          break;
        }
        if (d < primary) ++np;
      }
      if (!ok) continue;
      for (int d : rows[r]) used[d] = 1;
      self(self, rem - np);
      for (int d : rows[r]) used[d] = 0;
    }
  };
  dfs(dfs, primary);
  return total;
}
