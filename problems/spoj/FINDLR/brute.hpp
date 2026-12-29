#pragma once
// 愚直解。係数 c をすべて試し、2K 項に合うものの次の項を集める。どれも同じ値になることも確かめる。K と M が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const vector<Case> &cases;
  vector<u32> ans;
  Solver(const vector<Case> &cases) : cases(cases) {}

  void run() {
    for (const Case &cs : cases) {
      const int k = cs.a.size() / 2;
      const u32 m = cs.m;
      vector<u32> c(k, 0);
      long long found = -1;
      for (;;) {
        bool ok = true;
        for (int n = k; n < 2 * k && ok; ++n) {
          u64 v = 0;
          for (int i = 0; i < k; ++i) v += (u64)c[i] * cs.a[n - 1 - i];
          ok = v % m == cs.a[n];
        }
        if (ok) {
          u64 v = 0;
          for (int i = 0; i < k; ++i) v += (u64)c[i] * cs.a[2 * k - 1 - i];
          v %= m;
          if (found >= 0 && (u64)found != v) found = 1ll << 40;  // 一意でなければ、ありえない値を出す
          else if (found != (1ll << 40)) found = v;
        }
        int i = 0;
        while (i < k && ++c[i] == m) c[i++] = 0;
        if (i == k) break;
      }
      ans.push_back(found < 0 || found == (1ll << 40) ? ~0u : (u32)found);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
