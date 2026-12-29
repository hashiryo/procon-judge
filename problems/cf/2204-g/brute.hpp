#pragma once
// 愚直解。(駒の位置, 訪れたマスの集合) を左右と下の移動でたどり、集合の種類を数える。マスが 58 個以下のときだけ解ける。
#include <set>
#include <unordered_set>

struct Solver {
  const int n, m;
  const u32 mod;
  u32 ans = 0;
  Solver(int n, int m, u32 mod) : n(n), m(m), mod(mod) {}

  void run() {
    unordered_set<u64> seen;
    set<u64> paths;
    vector<u64> stack;
    auto visit = [&](int cell, u64 mask) {
      mask |= 1ull << cell;
      const u64 key = mask * 64 + cell;
      if (seen.insert(key).second) stack.push_back(key), paths.insert(mask);
    };
    visit(0, 0);
    while (!stack.empty()) {
      const u64 key = stack.back();
      stack.pop_back();
      const int cell = key % 64, r = cell / m, c = cell % m;
      const u64 mask = key / 64;
      if (c > 0) visit(cell - 1, mask);
      if (c + 1 < m) visit(cell + 1, mask);
      if (r + 1 < n) visit(cell + m, mask);
    }
    ans = paths.size() % mod;
  }

  u32 answer() const { return ans; }
};
