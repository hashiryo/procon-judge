#pragma once
// pj testdata crosscheck の愚直解。行の部分集合をすべて試し、主の列をちょうど 1 回、従の列を
// 高々 1 回覆うものを数える。主の列を 1 つも覆わない行は選ばない (使える行だけを並べて数える)。
// 小さい入力 (seed 1000 以上、列 <= 64、使える行 <= 18) だけを想定する。
#include <cassert>
#include <vector>

inline long long solve(int primary, int secondary, const std::vector<std::vector<int>> &rows) {
  const int C = primary + secondary;
  assert(C <= 64);
  std::vector<unsigned long long> masks;
  for (const auto &row : rows) {
    unsigned long long m = 0;
    bool usable = false;
    for (int c : row) {
      assert(0 <= c && c < C);
      m |= 1ull << c;
      if (c < primary) usable = true;
    }
    if (usable) masks.push_back(m);
  }
  const int n = (int)masks.size();
  assert(n <= 18);
  const unsigned long long full = primary == 64 ? ~0ull : ((1ull << primary) - 1);
  long long total = 0;
  for (unsigned long long s = 0; s < (1ull << n); ++s) {
    unsigned long long m = 0;
    bool ok = true;
    for (int i = 0; i < n && ok; ++i)
      if (s >> i & 1) {
        if (m & masks[i]) ok = false;
        m |= masks[i];
      }
    if (ok && (m & full) == full) ++total;
  }
  return total;
}
