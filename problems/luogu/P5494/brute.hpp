#pragma once
// 愚直解 (pj testdata crosscheck 用)。多重集合を値ごとの個数の配列で持ち、操作をそのまま行う。
// 小さい入力だけを想定する。
#include "pj.hpp"

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    vector<vector<long long>> cnt(1, a);
    vector<long long> ans;
    for (auto &e : ops) {
      const int p = (int)e[1];
      if (e[0] == 0) {
        vector<long long> nw(n, 0);
        for (int i = (int)e[2]; i <= (int)e[3] && i < n; ++i) nw[i] = cnt[p][i], cnt[p][i] = 0;
        cnt.push_back(nw);
      } else if (e[0] == 1) {
        const int t = (int)e[2];
        for (int i = 0; i < n; ++i) cnt[p][i] += cnt[t][i], cnt[t][i] = 0;
      } else if (e[0] == 2) {
        cnt[p][(int)e[3]] += e[2];
      } else if (e[0] == 3) {
        long long s = 0;
        for (int i = (int)e[2]; i <= (int)e[3] && i < n; ++i) s += cnt[p][i];
        ans.push_back(s);
      } else {
        long long k = e[2], v = -1;
        for (int i = 0; i < n && v < 0; ++i) {
          if (k <= cnt[p][i]) v = i;
          else k -= cnt[p][i];
        }
        ans.push_back(v);
      }
    }
    return ans;
  }
};
