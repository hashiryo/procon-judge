#pragma once
// 愚直解。角 (取れる cell) を 1 つずつ取る再帰で標準ヤング盤を数える。小さい形 (gen.py の seed 1000 以上) だけで使う。
#include <map>
#include <vector>

namespace brute_hook {
inline unsigned count(const vector<int> &lam, map<vector<int>, unsigned> &memo) {
  if (lam.empty()) return 1;
  auto it = memo.find(lam);
  if (it != memo.end()) return it->second;
  unsigned long long s = 0;
  for (int i = 0; i < (int)lam.size(); ++i) {
    if (i + 1 < (int)lam.size() && lam[i] == lam[i + 1]) continue;
    auto nx = lam;
    --nx[i];
    if (nx[i] == 0) nx.pop_back();
    s += count(nx, memo);
  }
  return memo[lam] = (unsigned)(s % 998244353);
}
}  // namespace brute_hook

unsigned run(const vector<int> &rows) {
  vector<int> lam;
  for (int r : rows)
    if (r > 0) lam.push_back(r);
  map<vector<int>, unsigned> memo;
  return brute_hook::count(lam, memo);
}
