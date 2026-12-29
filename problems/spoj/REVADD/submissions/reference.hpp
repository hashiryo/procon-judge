#pragma once
// 参照実装 (submissions/search.hpp を固定したもの)。
// N が L 桁のとき、2 つの表し方は (L-1) 桁の x (繰り上がりで L 桁になる) と L 桁の y (繰り上がりなし)。どちらも N の先頭と末尾は 1。
// N の下の桁と上の桁を両端から決め、x と y の桁の組の和と繰り上がりを状態にして探索する。行き止まりの状態は覚えておく。
#include <algorithm>
#include <cstring>

struct Solver {
  vector<u64> ans;
  u64 p10[20];
  char dead[20][2][2][2][2][10];
  int L = 0, full = 0;
  vector<u64> found;

  bool rec(int i, int al, int ah, int bl, int bh, int h, u64 value) {
    char &d = dead[i][al][ah][bl][bh][h];
    if (d) return false;
    value += h * p10[L - 1 - i];
    bool ok = false;
    if (i == full) {
      if (L % 2) {
        // y の中央の組の和は偶数。x の下と上の繰り上がりが中央で合う。
        if (al == ah)
          for (int s = 0; s <= 18 && !ok; s += 2)
            if ((s + bl) % 10 == h && (s + bl) / 10 == bh) found.push_back(value), ok = true;
      } else {
        // y の中央の 2 桁の組と、x の中央の桁 (組の和は偶数)。
        for (int s = i == 0 ? 1 : 0; s <= 18; ++s) {
          const int n = (s + bl) % 10, nl = (s + bl) / 10;
          if (s + nl != 10 * bh + h) continue;
          for (int t = 0; t <= 18; t += 2)
            if (t + al == 10 * ah + n) {
              found.push_back(value + n * p10[i]), ok = true;
              break;
            }
        }
      }
    } else {
      for (int s = i == 0 ? 1 : 0; s <= 18; ++s) {
        const int n = (s + bl) % 10, nbl = (s + bl) / 10, nbh = 10 * bh + h - s;
        if (nbh < 0 || nbh > 1) continue;
        for (int t = (n - al + 10) % 10; t <= 18; t += 10) {
          if (i == 0 && t == 0) continue;
          for (int c = 0; c <= 1; ++c) {
            const int nh = t + c - 10 * ah;
            if (nh >= 0 && nh <= 9) ok |= rec(i + 1, (t + al) / 10, c, nbl, nbh, nh, value + n * p10[i]);
          }
        }
      }
    }
    if (!ok) d = 1;
    return ok;
  }

  void run() {
    p10[0] = 1;
    for (int i = 1; i < 20; ++i) p10[i] = p10[i - 1] * 10;
    for (L = 3; ans.size() < 5000; ++L) {
      full = L % 2 ? L / 2 : L / 2 - 1;
      memset(dead, 0, sizeof(dead));
      found.clear();
      rec(0, 0, 1, 0, 0, 1, 0);
      sort(found.begin(), found.end());
      found.erase(unique(found.begin(), found.end()), found.end());
      ans.insert(ans.end(), found.begin(), found.end());
    }
    ans.resize(5000);
  }

  const vector<u64> &answer() const { return ans; }
};
